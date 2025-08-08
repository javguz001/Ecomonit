/*
 * Simple Temperature Sensor for ESP32
 * Minimal example for temperature monitoring
 */

#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

// Configuration
const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";
const char* serverURL = "http://your-replit-app.replit.app";
const char* deviceID = "TEMP_SENSOR_01";

#define TEMP_PIN A0  // Temperature sensor analog pin
#define LED_PIN 2    // Status LED

unsigned long lastReading = 0;
const unsigned long interval = 60000; // 1 minute

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  
  // Connect to WiFi
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    Serial.print(".");
  }
  Serial.println("WiFi connected!");
}

void loop() {
  if (millis() - lastReading >= interval) {
    if (WiFi.status() == WL_CONNECTED) {
      readAndSendTemperature();
      digitalWrite(LED_PIN, HIGH);
      delay(100);
      digitalWrite(LED_PIN, LOW);
    }
    lastReading = millis();
  }
  delay(1000);
}

void readAndSendTemperature() {
  // Read temperature from analog sensor (e.g., TMP36)
  int sensorValue = analogRead(TEMP_PIN);
  float voltage = sensorValue * (3.3 / 4095.0);
  float temperature = (voltage - 0.5) * 100.0; // TMP36 formula
  
  // Send to server
  HTTPClient http;
  http.begin(String(serverURL) + "/api/readings");
  http.addHeader("Content-Type", "application/json");
  
  StaticJsonDocument<150> doc;
  doc["device_id"] = deviceID;
  doc["value"] = temperature;
  doc["unit"] = "°C";
  doc["quality"] = "good";
  
  String payload;
  serializeJson(doc, payload);
  
  int httpCode = http.POST(payload);
  
  Serial.printf("Temperature: %.2f°C, HTTP: %d\n", temperature, httpCode);
  
  http.end();
}