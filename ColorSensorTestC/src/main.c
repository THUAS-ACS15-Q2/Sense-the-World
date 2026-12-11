// main.c
// Colour sensor test - Skittle sorting machine, group 15 (Sprint 1)
// Plain C (this is a .c file), Arduino framework, no extra libraries. Everything is in this one file.
//
// What it does:
//  - Every 5 seconds it automatically measures the colour and prints the raw values,
//    the percentages, how long the measurement took and the colour.
//  - Calibrating: hold a Skittle in front of the sensor and type a letter in the Serial Monitor:
//      r = red, o = orange, y = yellow, g = green, p = purple
//    The last reading is then saved as the reference for that colour.
//
// Wiring (ESP32 DevKit V1 -> TCS34725):
//   3V3 -> VIN,  GND -> GND,  D21 -> SDA,  D22 -> SCL,  D4 -> LED
//
// Register numbers come from the TCS3472 datasheet (ams-OSRAM).
// Idea of averaging a few short readings per Skittle: Pennings (n.d.), M&M and Skittles sorting machine.

#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <Arduino.h>          // pinMode, digitalWrite, millis, delay and the I2C functions (all C functions)
#include "driver/uart.h"      // to read the letters typed in the Serial Monitor

// Arduino calls setup() and loop() as C++ functions. In a .c file we have to tell the
// compiler the exact names Arduino looks for, otherwise they are not found when building.
void setup(void) __asm__("_Z5setupv");
void loop(void) __asm__("_Z4loopv");

// ---------- Pins ----------
#define SDA_PIN  21          // I2C data
#define SCL_PIN  22          // I2C clock
#define LED_PIN  4           // LED pin on the sensor board (1 = LED on)

// ---------- I2C settings ----------
#define I2C_BUS       0        // the ESP32 has 2 I2C buses, we use bus 0
#define I2C_TIMEOUT   100      // ms
#define I2C_SPEED     100000   // 100 kHz
#define SENSOR_ADDR   0x29     // I2C address of the TCS34725

// ---------- Sensor registers (from the datasheet) ----------
#define CMD_BIT       0x80     // every register number must be sent with this bit
#define AUTO_INC      0x20     // read several registers in one go
#define REG_ENABLE    0x00     // turn the sensor on
#define REG_ATIME     0x01     // integration time
#define REG_CONTROL   0x0F     // gain
#define REG_ID        0x12     // chip ID
#define REG_CDATAL    0x14     // first data register (clear, red, green, blue follow)

#define ENABLE_PON    0x01     // power on
#define ENABLE_AEN    0x02     // start measuring
#define ATIME_50MS    0xEB     // 50 ms integration time (how long the sensor collects light)
#define GAIN_4X       0x01     // 4x amplification

// ---------- Colour numbers ----------
#define COLOR_RED     0
#define COLOR_ORANGE  1
#define COLOR_YELLOW  2
#define COLOR_GREEN   3
#define COLOR_PURPLE  4
#define COLOR_UNKNOWN 5        // goes to the rejection bin
#define NUMBER_OF_COLORS 5     // real colours (unknown not counted)

// ---------- Measuring settings ----------
#define NUMBER_OF_READINGS 3      // readings averaged per Skittle
#define WAIT_MS            60     // wait a bit longer than 50 ms for a new reading
#define MIN_CLEAR_VALUE    100    // below this: too dark (nothing in front of the sensor)
#define MAX_CLEAR_VALUE    20000  // above this: sensor overloaded (max is 21504 at 50 ms)
#define MAX_DISTANCE       40     // max "distance" to a reference colour, else UNKNOWN
#define INTERVAL_MS        5000   // check the colour every 5 seconds

// One measurement from the sensor
typedef struct {
    uint16_t red;
    uint16_t green;
    uint16_t blue;
    uint16_t clear;   // total light, no filter
} RgbReading;

// Reference colours as percentages: {red %, green %, blue %}
// !! Starting values. Replace them with your own measured values after calibrating. !!
static int referenceColors[NUMBER_OF_COLORS][3] = {
    {50, 25, 25},   // COLOR_RED
    {52, 30, 18},   // COLOR_ORANGE
    {42, 39, 19},   // COLOR_YELLOW
    {32, 45, 23},   // COLOR_GREEN
    {38, 31, 31}    // COLOR_PURPLE
};

static const char *colorNames[] = {"RED", "ORANGE", "YELLOW", "GREEN", "PURPLE", "UNKNOWN"};


// =====================================================================
//  Small helpers for talking to the sensor over I2C
// =====================================================================

// Writes one value into one sensor register. Returns true if it worked.
static bool writeRegister(uint8_t reg, uint8_t value) {
    uint8_t data[2];
    data[0] = CMD_BIT | reg;
    data[1] = value;
    return i2cWrite(I2C_BUS, SENSOR_ADDR, data, 2, I2C_TIMEOUT) == ESP_OK;
}

// Reads "length" bytes, starting at register "reg", into buffer. Returns true if it worked.
static bool readRegisters(uint8_t reg, uint8_t *buffer, int length) {
    uint8_t command = CMD_BIT | AUTO_INC | reg;
    size_t bytesRead = 0;
    if (i2cWriteReadNonStop(I2C_BUS, SENSOR_ADDR, &command, 1, buffer, length, I2C_TIMEOUT, &bytesRead) != ESP_OK) {
        return false;
    }
    return bytesRead == (size_t)length;
}

// Turns a reading into percentages (red %, green %, blue %),
// so a darker or lighter reading of the same colour gives the same numbers.
static void toPercent(RgbReading reading, int percent[3]) {
    uint32_t sum = (uint32_t)reading.red + reading.green + reading.blue;
    if (sum == 0) {          // avoid dividing by zero
        sum = 1;
    }
    percent[0] = (int)(reading.red   * 100 / sum);
    percent[1] = (int)(reading.green * 100 / sum);
    percent[2] = (int)(reading.blue  * 100 / sum);
}


// =====================================================================
//  Colour sensor functions
// =====================================================================

// Turns the white LED on the sensor board on (true) or off (false).
void ColorSensor_setLed(bool on) {
    digitalWrite(LED_PIN, on ? HIGH : LOW);
}

// Starts the LED, I2C and the sensor. Returns true if the sensor was found.
bool ColorSensor_init(void) {
    // LED pin as output, LED on
    pinMode(LED_PIN, OUTPUT);
    ColorSensor_setLed(true);

    // Start I2C on GPIO21 / GPIO22
    if (i2cInit(I2C_BUS, SDA_PIN, SCL_PIN, I2C_SPEED) != ESP_OK) {
        return false;
    }

    // Check the chip ID: 0x44 or 0x4D = TCS3472x, 0x10 = some copies of the board
    uint8_t id = 0;
    if (!readRegisters(REG_ID, &id, 1)) {
        return false;                      // nothing answered on address 0x29
    }
    if (id != 0x44 && id != 0x4D && id != 0x10) {
        return false;                      // something answered, but not a TCS34725
    }

    // Settings and switch on
    writeRegister(REG_ATIME, ATIME_50MS);
    writeRegister(REG_CONTROL, GAIN_4X);
    writeRegister(REG_ENABLE, ENABLE_PON);
    delay(3);                              // datasheet: wait at least 2.4 ms after power on
    writeRegister(REG_ENABLE, ENABLE_PON | ENABLE_AEN);
    delay(WAIT_MS);    // wait for the first measurement
    return true;
}

// Measures the colour: 3 readings averaged, result stored in *reading. Takes about 240 ms.
void ColorSensor_read(RgbReading *reading) {
    uint8_t data[8];
    uint32_t sumR = 0, sumG = 0, sumB = 0, sumC = 0;

    // Wait once first, so the old reading (from before the Skittle arrived) is replaced
    delay(WAIT_MS);

    for (int i = 0; i < NUMBER_OF_READINGS; i++) {
        // 8 bytes: clear, red, green, blue (2 bytes each, low byte first)
        if (readRegisters(REG_CDATAL, data, 8)) {
            sumC += data[0] | (data[1] << 8);
            sumR += data[2] | (data[3] << 8);
            sumG += data[4] | (data[5] << 8);
            sumB += data[6] | (data[7] << 8);
        }
        delay(WAIT_MS);   // wait for the next new reading
    }

    reading->red   = sumR / NUMBER_OF_READINGS;
    reading->green = sumG / NUMBER_OF_READINGS;
    reading->blue  = sumB / NUMBER_OF_READINGS;
    reading->clear = sumC / NUMBER_OF_READINGS;
}

// Compares a reading with the reference colours.
// Returns COLOR_RED ... COLOR_PURPLE, or COLOR_UNKNOWN if nothing is close enough.
int ColorSensor_classify(RgbReading reading) {
    if (reading.clear < MIN_CLEAR_VALUE) {       // too dark
        return COLOR_UNKNOWN;
    }
    if (reading.clear > MAX_CLEAR_VALUE) {       // too bright, sensor overloaded
        return COLOR_UNKNOWN;
    }

    int percent[3];
    toPercent(reading, percent);

    int bestColor = COLOR_UNKNOWN;
    int bestDistance = 1000000;

    // Compare with every reference colour, remember the closest one
    for (int color = 0; color < NUMBER_OF_COLORS; color++) {
        int dr = percent[0] - referenceColors[color][0];
        int dg = percent[1] - referenceColors[color][1];
        int db = percent[2] - referenceColors[color][2];
        int distance = dr * dr + dg * dg + db * db;   // squared distance, no square root needed

        if (distance < bestDistance) {
            bestDistance = distance;
            bestColor = color;
        }
    }

    if (bestDistance > MAX_DISTANCE) {           // closest colour still too far away
        return COLOR_UNKNOWN;
    }
    return bestColor;
}

// Saves a reading as the new reference for one colour (calibration).
// Only kept until the ESP32 restarts (saving to flash comes in Sprint 2).
void ColorSensor_setReference(int color, RgbReading reading) {
    if (color < 0 || color >= NUMBER_OF_COLORS) {
        return;
    }
    toPercent(reading, referenceColors[color]);
}

// Returns the name of a colour as text, for printing. Example: "RED"
const char *ColorSensor_name(int color) {
    if (color < 0 || color > COLOR_UNKNOWN) {
        return "INVALID";
    }
    return colorNames[color];
}


// =====================================================================
//  Test program: setup() runs once, loop() runs again and again
// =====================================================================

static RgbReading lastReading = {0, 0, 0, 0};   // last measured values
static unsigned long previousMillis = 0;

void setup(void) {
    // UART driver for the USB cable, so we can read the letters typed in the Serial Monitor.
    // printf() also goes over this cable (115200 baud).
    uart_driver_install(UART_NUM_0, 256, 0, 0, NULL, 0);

    if (ColorSensor_init()) {
        printf("TCS34725 found!\n");
    } else {
        printf("TCS34725 NOT found... check the wiring\n");
        while (1) {
            delay(1000);   // stop here, nothing to do without a sensor
        }
    }
    previousMillis = millis() - INTERVAL_MS;   // measure right away the first time
}

void loop(void) {
    // ----- 1. Measure every 5 seconds (non-blocking timer with millis) -----
    unsigned long currentMillis = millis();
    if (currentMillis - previousMillis >= INTERVAL_MS) {
        previousMillis = currentMillis;

        unsigned long start = millis();
        ColorSensor_read(&lastReading);
        unsigned long readTime = millis() - start;   // how long a measurement takes (test CS2)

        int color = ColorSensor_classify(lastReading);
        int percent[3];
        toPercent(lastReading, percent);

        printf("R=%5d G=%5d B=%5d C=%5d | R%%=%2d G%%=%2d B%%=%2d | %4lu ms | %s\n",
               lastReading.red, lastReading.green, lastReading.blue, lastReading.clear,
               percent[0], percent[1], percent[2], readTime, ColorSensor_name(color));
    }

    // ----- 2. Calibration: read a letter from the Serial Monitor -----
    uint8_t letter;
    if (uart_read_bytes(UART_NUM_0, &letter, 1, 0) == 1) {
        int color = -1;
        if (letter == 'r') color = COLOR_RED;
        if (letter == 'o') color = COLOR_ORANGE;
        if (letter == 'y') color = COLOR_YELLOW;
        if (letter == 'g') color = COLOR_GREEN;
        if (letter == 'p') color = COLOR_PURPLE;

        if (color != -1 && lastReading.clear == 0) {
            printf(">>> No reading yet, wait 5 seconds and try again\n");
        } else if (color != -1) {
            ColorSensor_setReference(color, lastReading);
            printf(">>> Saved last reading as reference for %s\n", ColorSensor_name(color));
        }
    }
}
