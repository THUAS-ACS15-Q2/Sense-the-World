// main.cpp - Skittle sorter (group 15)
// For now only the display is connected (see display.cpp).

#include <Arduino.h>

// Functions from display.cpp
void Display_init();
void Display_update();

void setup()
{
    Serial.begin(115200);
    Display_init();              // start the OLED (start screen, then sorter screen)
}

void loop()
{
    Display_update();            // fake Skittle every 1.5 s + update the screen
}