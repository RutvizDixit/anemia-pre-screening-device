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
  particleSensor.setPulseAmplitudeRed(0x0A); 
  particleSensor.setPulseAmplitudeIR(0x0A);

  Serial.println("Place your finger on the sensor.");
}

void loop() {

  long irValue = particleSensor.getIR();

  if (irValue < 50000) {
    Serial.println("No finger detected.");
    delay(1000);
    return;
  }

  if (checkForBeat(irValue) == true) {

    long delta = millis() - lastBeat;
    lastBeat = millis();

    beatsPerMinute = 60 / (delta / 1000.0);

    if (beatsPerMinute < 255 && beatsPerMinute > 20) {
      Serial.print("Heart Rate (BPM): ");
      Serial.println(beatsPerMinute);
    }
  }

  delay(10);
}