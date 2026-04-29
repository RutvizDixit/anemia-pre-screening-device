#include <Wire.h>
#include "MAX30105.h"
#include "heartRate.h"
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// ---------------- OLED ----------------
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 
#define OLED_MOSI 23
#define OLED_CLK  18
#define OLED_DC   17
#define OLED_CS   5
#define OLED_RESET 16
#define OLED_RESET -1
Adafruit_SSD1306 display(128, 64,
  OLED_MOSI, OLED_CLK, OLED_DC, OLED_RESET, OLED_CS);

// ---------------- SENSOR ----------------
MAX30105 particleSensor;

// ---------------- BUTTON ----------------
#define BUTTON_PIN 15

// ---------------- PROFILE ----------------
int profile = 0;   // 0=Male, 1=Female, 2=Child
bool selectingProfile = true;
unsigned long pressStart = 0;
long riskThreshold = 60000;

// ---------------- HEART RATE ----------------
const byte RATE_SIZE = 4;
byte rates[RATE_SIZE];
byte rateSpot = 0;
long lastBeat = 0;
float beatsPerMinute;
int beatAvg;

void setup() {
  Serial.begin(115200);

  pinMode(BUTTON_PIN, INPUT_PULLUP);
  

  // OLED init
  if (!display.begin(SSD1306_SWITCHCAPVCC)) {
    Serial.println("OLED failed");
    while (1);
  }

  display.clearDisplay();
  display.setTextColor(WHITE);

  // MAX30102 init
  if (!particleSensor.begin(Wire, I2C_SPEED_FAST)) {
    Serial.println("MAX30102 not found");
    while (1);
  }

  particleSensor.setup();
  particleSensor.setPulseAmplitudeRed(0x24);
  particleSensor.setPulseAmplitudeIR(0x24);

  showProfileScreen();
}

void loop() {

  // -------- PROFILE SELECTION --------
  while (selectingProfile) {

    if (digitalRead(BUTTON_PIN) == LOW) {
      delay(300);  // debounce
      pressStart = millis();

      while (digitalRead(BUTTON_PIN) == LOW);

      unsigned long pressDuration = millis() - pressStart;

      if (pressDuration < 1500) {
        profile++;
        if (profile > 2) profile = 0;
      } else {
        selectingProfile = false;
        setThreshold();
        display.clearDisplay();
      }
    }

    showProfileScreen();
  }

  // -------- SENSOR READING --------
  long irValue = particleSensor.getIR();

  if (irValue < 5000) {
    showMessage("Place Finger Properly");
    return;
  }

  if (checkForBeat(irValue)) {

    long delta = millis() - lastBeat;
    lastBeat = millis();

    beatsPerMinute = 60 / (delta / 1000.0);

    if (beatsPerMinute < 255 && beatsPerMinute > 20) {
      rates[rateSpot++] = (byte)beatsPerMinute;
      rateSpot %= RATE_SIZE;

      beatAvg = 0;
      for (byte x = 0; x < RATE_SIZE; x++)
        beatAvg += rates[x];
      beatAvg /= RATE_SIZE;
    }
  }

  float spo2 = estimateSpO2();

  bool anemiaRisk = false;
  if (irValue < riskThreshold) {
    anemiaRisk = true;
  }

  displayData(beatAvg, spo2, anemiaRisk);
}

// ---------------- FUNCTIONS ----------------

void showProfileScreen() {

  display.clearDisplay();
  display.setCursor(0, 0);
  display.setTextSize(1);
  display.println("Select Profile:");

  display.setTextSize(2);
  if (profile == 0) display.println("Male");
  if (profile == 1) display.println("Female");
  if (profile == 2) display.println("Child");

  display.setTextSize(1);
  display.println("");
  display.println("Short Press: Change");
  display.println("Long Press: Confirm");

  display.display();
  delay(200);
}

void setThreshold() {

  // Tuned demo thresholds (adjust after testing IR values)
  if (profile == 0) riskThreshold = 60000;   // Male
  if (profile == 1) riskThreshold = 65000;   // Female
  if (profile == 2) riskThreshold = 70000;   // Child
}

void showMessage(String msg) {

  display.clearDisplay();
  display.setCursor(0, 25);
  display.setTextSize(1);
  display.println(msg);
  display.display();
}

void displayData(int bpm, float spo2, bool risk) {

  display.clearDisplay();

  display.setTextSize(1);
  display.setCursor(0, 0);
  display.print("HR: ");
  display.print(bpm);
  display.println(" bpm");

  display.print("SpO2: ");
  display.print(spo2);
  display.println(" %");

  display.println("");

  display.setTextSize(2);

  if (risk) {
    display.println("LOW Hb");
  } else {
    display.println("Normal");
  }

  display.display();
}

float estimateSpO2() {

  long red = particleSensor.getRed();
  long ir = particleSensor.getIR();

  float ratio = (float)red / (float)ir;
  float spo2 = 110 - 25 * ratio;

  if (spo2 > 100) spo2 = 100;
  if (spo2 < 80) spo2 = 80;

  return spo2;
}
  