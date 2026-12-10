#include <Arduino.h>

// IR obstacle sensor (FC-51 / HW-201)
// Range is set with the blue knob on the sensor, NOT in code.
// Tuned to trigger at ~1 cm.

const int sensorPin = 4;          // sensor OUT -> GPIO4 (D4)
const char *RANGE_LABEL = "1 cm"; // just a label, update if you retune the knob

int lastState = -1;

void setup()
{
  Serial.begin(115200);
  pinMode(sensorPin, INPUT_PULLUP);
  Serial.print("IR sensor ready, trigger range ~");
  Serial.println(RANGE_LABEL);
}

void loop()
{
  int state = digitalRead(sensorPin);
  if (state != lastState)
  {
    if (state == LOW)
    {
      Serial.print("Object detected (<= ");
      Serial.print(RANGE_LABEL);
      Serial.println(")");
    }
    else
    {
      Serial.println("Clear");
    }
    lastState = state;
  }
  delay(50);
}