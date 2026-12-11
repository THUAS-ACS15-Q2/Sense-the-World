# Skittle Sorter

Code for a Skittle Sorter and stats dashboard, made as Group 15's
Q2 project for the ACS course at The Hague University of Applied Sciences.

The project uses C++ for the ESP32's code and Python for the dashboard,
which the board can send stats to.

## Project structure

| Folder        | What it is                                              |
|---------------|---------------------------------------------------------|
| `stats_dash/` | Python stats server + Streamlit dashboard               |
| `supasonic/`  | ESP32 code for the HC-SR04 ultrasonic sensor (jam check)|
| `display/`    | ESP32 code for the OLED display (skittle counts)        |

## Requirements

### For dashboard:
- Python & pip
- Install requirements with `pip install -r requirements.txt`

### For ESP32:
- ESP32 DevKit (ESP32-WROOM-32)
- [VS Code](https://code.visualstudio.com/) with the **PlatformIO** extension
- USB **data** cable (micro-USB), not a charge-only one
- CP210x USB driver (if the board doesn't show up as a COM port)

## How to run

### For dashboard:

1. Copy `.env.example` to `stats_dash`, rename it to `.env`.
2. Set a good password in `.env` and pass it on to your ESP32, so that it knows to send it with the header.
3. Run (or set up a service to do it) `py`/`python`/`python3` `server.py` to set up the stat REST API.
4. Load the dashboard with `streamlit run dashboard.py`.

**Ports**: 8000 for POSTing stats, 8501 for dashboard.

### For ESP32 (ultrasonic sensor):

1. Open the `supasonic` folder in VS Code with PlatformIO.
2. Wire the HC-SR04 to the ESP32:

   | HC-SR04 | ESP32 |
   |---------|-------|
   | VCC     | 3V3   |
   | GND     | GND   |
   | Trig    | D5    |
   | Echo    | D18   |

   > If you power the sensor from 5V instead, put a voltage divider
   > (1 kΩ + 2 kΩ) on Echo. 5V on an ESP32 pin can damage it.

3. Select the `supasonic` project in the PlatformIO status bar, then click **Upload**.
4. Open the **Serial Monitor** at **115200 baud**.

The sensor prints raw data as `echo_us,distance_cm`, 10 times per second.
`0,0.0` means no echo (too close, too far, or a wiring problem).
The HC-SR04 can't measure below ~2 cm. Use the raw output to calibrate
the jam threshold.
### For OLED display:

1. Copy `display.h` and `Display.cpp` from `Display/` into the ESP32 project's `src/` folder.
2. Wire the OLED (SSD1306, 128x64, I2C address `0x3C`) to the ESP32:

   | OLED | ESP32 |
   |------|-------|
   | VCC  | 3V3   |
   | GND  | GND   |
   | SDA  | D21   |
   | SCL  | D22   |

   > Use 3V3, not 5V. The display shares SDA/SCL with other I2C devices.

3. In `platformio.ini`, add `lib_deps = olikraus/U8g2`.
4. In `main.cpp`, add `#include "display.h"`, call `Display_init();` in `setup()`
