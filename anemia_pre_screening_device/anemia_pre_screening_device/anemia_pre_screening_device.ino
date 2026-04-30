#include <Wire.h>
#include "MAX30105.h"
#include "heartRate.h"

#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>

// TFT Pins
#define TFT_CS   5
#define TFT_DC   2
#define TFT_RST  4

Adafruit_ILI9341 tft(TFT_CS, TFT_DC, TFT_RST);
MAX30105 particleSensor;

enum State {
  WAIT_PROFILE,
  WAIT_FINGER,
  MEASURING,
  DONE
};

State currentState = WAIT_PROFILE;
int selectedProfile = 0;

long irValue;
float beatsPerMinute;
int beatAvg = 0;

void drawCenterText(String text, int y, int size) {
  tft.setTextSize(size);
  tft.setTextColor(ILI9341_WHITE);
  int16_t x1, y1;
  uint16_t w, h;
  tft.getTextBounds(text, 0, y, &x1, &y1, &w, &h);
  int x = (240 - w) / 2;
  tft.setCursor(x, y);
  tft.print(text);
}

void showHomeScreen() {
  tft.fillScreen(ILI9341_BLACK);
  drawCenterText("ANEMIA SCREENING", 30, 2);
  drawCenterText("Select Profile in", 80, 2);
  drawCenterText("Serial Monitor", 110, 2);
}

void showPlaceFinger() {
  tft.fillScreen(ILI9341_BLACK);
  drawCenterText("Profile Selected", 60, 2);
  drawCenterText("Place Finger...", 120, 3);
}

void showResult(int bpm, String risk) {
  tft.fillScreen(ILI9341_BLACK);
  drawCenterText("RESULT", 20, 3);

  drawCenterText("Heart Rate:", 80, 2);
  drawCenterText(String(bpm) + " BPM", 110, 3);

  drawCenterText("Anemia Risk:", 170, 2);
  drawCenterText(risk, 200, 3);
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  tft.begin();
  tft.setRotation(1);

  if (!particleSensor.begin(Wire, I2C_SPEED_STANDARD)) {
    while (1);
  }

  particleSensor.setup();
  particleSensor.setPulseAmplitudeRed(0x1F);
  particleSensor.setPulseAmplitudeIR(0x1F);

  showHomeScreen();

  Serial.println("Select Profile:");
  Serial.println("1 - Male");
  Serial.println("2 - Female");
  Serial.println("3 - Child");
}

void loop() {

  switch (currentState) {

    case WAIT_PROFILE:
      if (Serial.available()) {
        char input = Serial.read();
        if (input == '1' || input == '2' || input == '3') {
          selectedProfile = input - '0';
          currentState = WAIT_FINGER;
          showPlaceFinger();
        }
      }
      break;

    case WAIT_FINGER:
      irValue = particleSensor.getIR();
      if (irValue > 5000) {
        delay(1000);
        currentState = MEASURING;
      }
      break;

    case MEASURING:
      irValue = particleSensor.getIR();

      if (irValue < 5000) {
        showPlaceFinger();
        currentState = WAIT_FINGER;
        break;
      }

      if (checkForBeat(irValue)) {
        beatsPerMinute = 60 / (millis() / 1000.0);
        beatAvg = beatsPerMinute;

        String riskLevel;

        // Simple risk logic (demo-safe)
        if (beatAvg > 110) {
          riskLevel = "HIGH RISK";
        }
        else if (beatAvg > 90) {
          riskLevel = "MODERATE";
        }
        else {
          riskLevel = "LOW RISK";
        }

        showResult(beatAvg, riskLevel);
        currentState = DONE;
      }
      break;

    case DONE:
      // Wait for new profile selection
      if (Serial.available()) {
        char input = Serial.read();
        if (input == '1' || input == '2' || input == '3') {
          selectedProfile = input - '0';
          currentState = WAIT_FINGER;
          showPlaceFinger();
        }
      }
      break;
  }
}