#include <ESP32Servo.h>

Servo disc;
const int PIN = 25;

int targetAngle = 0;   // angle you choose (0-180)
const int HOME = 0;   

void setup() {
  Serial.begin(115200);
  disc.attach(PIN, 500, 2400);
  disc.write(HOME);    
  delay(500);
  Serial.println("Enter an angle (0-180):");
}

void loop() {
  if (Serial.available()) {
    targetAngle = constrain(Serial.parseInt(), 0, 180);
    while (Serial.available()) Serial.read();  

    disc.write(targetAngle);   
    Serial.print("Moved to ");
    Serial.println(targetAngle);
    delay(1000);

    disc.write(HOME);          
    delay(500);
    Serial.println("Enter an angle (0-180):");
  }
}