#include <Wire.h>
#include "LCD.h"
#include "Battery.h"

#define ONBOARD_LED 35
#define VEXT_GPIO 36

LCD lcd;
Battery battery;

void setup() {
  pinMode(ONBOARD_LED, OUTPUT);
  digitalWrite(ONBOARD_LED, HIGH);

  Serial.begin(115200);
  delay(500);
  lcd.begin();
  lcd.drawLogo();
  delay(2000);

  battery.begin();
}

void loop() {
  digitalWrite(VEXT_GPIO, HIGH);
  digitalWrite(ONBOARD_LED, HIGH);
  lcd.clear();
  lcd.print(0, 0, "WaterWars", 2);
  float v = battery.readVoltage();
  float val = (int)(v * 10.0) / 10.0;
  lcd.print(0, 24, "Vbat: " + String(val).substring(0, 3), 1);
  lcd.print(0, 48, "Count: " + String(millis() / 1000), 1);
  lcd.display();
  digitalWrite(ONBOARD_LED, LOW);
  digitalWrite(VEXT_GPIO, LOW);
  delay(1000);
}
