// display.cpp - everything for the OLED display (Skittle sorter, group 15)
// Author: Atax <student number>
// For now the colour sensor is not connected, so this file also makes fake
// Skittles: every 1.5 s a random colour is counted and shown.
// OLED: 0.96" SSD1306, 128 x 64 pixels, I2C (SDA -> D21, SCL -> D22).
// Set up like the course guide "Getting Started with Sensors and Displays on
// the ESP32" (Peterse & van der Velde, 2026), Example 1.

#include <Arduino.h>
#include <U8g2lib.h>             // OLED library

#define SDA_PIN        21        // I2C data
#define SCL_PIN        22        // I2C clock
#define SORT_TIME_MS   1500      // one fake Skittle every 1.5 s

// The OLED: SSD1306 chip, 128x64, F = whole screen kept in RAM, hardware I2C
U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE, SCL_PIN, SDA_PIN);

const char *colorNames[5] = { "RED", "ORANGE", "YELLOW", "GREEN", "PURPLE" };
int counts[5] = { 0, 0, 0, 0, 0 };   // red, orange, yellow, green, purple
int lastColor = -1;                  // last colour (-1 = none yet)
unsigned long lastTime = 0;          // time of the last Skittle (ms)

// Name of a colour: 0 -> "RED", ... (-1 -> "-")
const char *colorName(int color)
{
    if (color < 0 || color > 4) {
        return "-";
    }
    return colorNames[color];
}

// Start screen
void showSplash()
{
    u8g2.clearBuffer();                  // 1. clear the picture in RAM
    u8g2.setFont(u8g2_font_7x14B_tr);    // big bold font
    u8g2.drawStr(15, 25, "SKITTLE");     // 2. draw text at x, y (y = bottom of the letters)
    u8g2.drawStr(15, 45, "SORTER");
    u8g2.setFont(u8g2_font_6x10_tr);     // small font
    u8g2.drawStr(15, 60, "group 15");
    u8g2.sendBuffer();                   // 3. send the picture to the OLED
}

// Sorter screen: total, last colour and the 5 counts
void showCounts()
{
    char line[22];                       // one line of text (max 21 letters)
    int total = counts[0] + counts[1] + counts[2] + counts[3] + counts[4];

    u8g2.clearBuffer();                  // 1. clear the picture
    u8g2.setFont(u8g2_font_6x10_tr);     // small font

    snprintf(line, sizeof(line), "SORTER    Total:%3d", total);       // title + total
    u8g2.drawStr(0, 10, line);
    u8g2.drawHLine(0, 13, 128);                                       // line under the title

    snprintf(line, sizeof(line), "Last: %s", colorName(lastColor));   // last colour
    u8g2.drawStr(0, 25, line);

    snprintf(line, sizeof(line), "Red:   %2d", counts[0]);  u8g2.drawStr(0, 40, line);   // left column
    snprintf(line, sizeof(line), "Orange:%2d", counts[1]);  u8g2.drawStr(0, 51, line);
    snprintf(line, sizeof(line), "Yellow:%2d", counts[2]);  u8g2.drawStr(0, 62, line);
    snprintf(line, sizeof(line), "Green: %2d", counts[3]);  u8g2.drawStr(68, 40, line);  // right column
    snprintf(line, sizeof(line), "Purple:%2d", counts[4]);  u8g2.drawStr(68, 51, line);

    u8g2.sendBuffer();                   // 3. send the picture to the OLED
}

// ---- Called from main.cpp ----

// Start the OLED, start screen for 2 s, then the empty sorter screen
void Display_init()
{
    u8g2.setI2CAddress(0x3C << 1);       // OLED address 0x3C (U8g2 wants it shifted left)
    u8g2.begin();                        // start I2C and the OLED

    showSplash();
    delay(2000);                         // start screen for 2 s (only once, at start-up)
    showCounts();                        // empty sorter screen
    lastTime = millis();
}

// Call this in loop(): every 1.5 s make a fake Skittle and update the screen
void Display_update()
{
    if (millis() - lastTime >= SORT_TIME_MS) {     // 1.5 s passed? (no delay, loop keeps running)
        lastTime = millis();
        lastColor = random(0, 5);                  // random colour 0..4
        counts[lastColor]++;                       // count it
        showCounts();                              // update the OLED
        Serial.printf("Sorted %s -> R=%d O=%d Y=%d G=%d P=%d\n", colorName(lastColor),
                      counts[0], counts[1], counts[2], counts[3], counts[4]);
    }
}