#include <Wire.h>
#include "MAX30105.h"//
#include "heartRate.h"

MAX30105 particleSensor;

void setup() {
  Serial.begin(115200);
  Serial.println("Initializing MAX30102...");

  if (!particleSensor.begin(Wire, I2C_SPEED_STANDARD)) {
    Serial.println("Sensor not found");
    while (1);
  }

  particleSensor.setup();
  Serial.println("Sensor Ready");
}

void loop() {
  long irValue = particleSensor.getIR();
  Serial.print("IR Value: ");
  Serial.println(irValue);
  delay(1000);
  long lastBeat = 0;
float beatsPerMinute;

void loop() {
  long irValue = particleSensor.getIR();

  if (checkForBeat(irValue)) {
    long delta = millis() - lastBeat;
    lastBeat = millis();
    beatsPerMinute = 60 / (delta / 1000.0);

    Serial.print("BPM: ");
    Serial.println(beatsPerMinute);
  }
}
}
