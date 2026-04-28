#include <Wire.h>
#include "MAX30105.h"
#include "heartRate.h"

MAX30105 particleSensor;

long lastBeat = 0;  
float beatsPerMinute;
int beatAvg;

void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println("Initializing MAX30102...");

  // Initialize sensor
  if (!particleSensor.begin(Wire, I2C_SPEED_STANDARD)) {
    Serial.println("MAX30102 not found. Check wiring.");
    while (1);
  }

  Serial.println("Sensor detected.");

  // Configure sensor settings
  particleSensor.setup(); 
  particleSensor.setPulseAmplitudeRed(0x24); 
  particleSensor.setPulseAmplitudeIR(0x24);

  Serial.println("Place your finger on the sensor.");
}

void loop() {

  long irValue = particleSensor.getIR();
  long redValue = particleSensor.getRed();

  if (checkForBeat(irValue)) {
    long delta = millis() - lastBeat;
    lastBeat = millis();
    beatsPerMinute = 60 / (delta / 1000.0);
  }

  float ratio = 0;
  if (irValue > 0) {
    ratio = (float)redValue / (float)irValue;
  }

  Serial.print("BPM: ");
  Serial.print(beatsPerMinute);
  Serial.print("  Ratio: ");
  Serial.println(ratio);

  if (ratio < 0.5) {
    Serial.println("Status: Possible Low Hemoglobin");
  } else {
    Serial.println("Status: Normal Range");
  }

  delay(2000);
}
