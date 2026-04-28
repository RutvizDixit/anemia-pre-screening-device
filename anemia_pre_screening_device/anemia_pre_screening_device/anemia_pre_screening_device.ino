void setup() {
  Serial.begin(115200);
  Serial.println("ESP32 Booting...");
}

void loop() {
  Serial.println("System Running...");
  delay(2000);
}
