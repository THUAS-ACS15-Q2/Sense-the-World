#include <Arduino.h>
#include <ESP32Servo.h>

Servo myServo;

const int SERVO_PIN = 25;
const int HOME_ANGLE = 0;

void moveAndReturn(int targetAngle, int waitMs) {
  targetAngle = constrain(targetAngle, 0, 180);
  myServo.write(targetAngle);
  delay(waitMs);

  myServo.write(HOME_ANGLE);
  delay(500);
}

void setup() {
  Serial.begin(115200); 
  myServo.attach(SERVO_PIN, 500, 2400);
  myServo.write(HOME_ANGLE);
  delay(500);

  Serial.println("Type an angle (0~180):");
}

void loop() {
  if (Serial.available() > 0) {
    int inputAngle = Serial.parseInt(); 
    moveAndReturn(inputAngle, 1000);
  }
}