#include <Arduino.h>

const int trigPin = 5;    // Trig -> D5
const int echoPin = 18;   // Echo -> D18

void setup() {
  Serial.begin(115200);
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);
  Serial.println("echo_us,distance_cm");
}

void loop() {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  long us = pulseIn(echoPin, HIGH, 30000);   // 0 = no echo
  float cm = us * 0.0343 / 2;

  Serial.printf("%ld,%.1f\n", us, cm);
  delay(100);
}