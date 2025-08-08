/*
 * Multi-Sensor Array for ESP32
 * Supports multiple sensors with IPv6 connectivity
 */

#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <DHT.h>

// Network configuration
const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";
const char* serverURL = "http://your-replit-app.replit.app";

// Sensor pins and configuration
#define DHT1_PIN 2
#define DHT2_PIN 4
#define MQ135_PIN A0
#define LDR_PIN A1
#define VIBRATION_PIN 5

DHT dht1(DHT1_PIN, DHT22);
DHT dht2(DHT2_PIN, DHT22);

// Device configuration
struct SensorConfig {
  String deviceID;
  String sensorType;
  String location;
};

SensorConfig sensors[] = {
  {"MULTI_TEMP_1", "temperature", "Zone A"},
  {"MULTI_HUMID_1", "humidity", "Zone A"},
  {"MULTI_TEMP_2", "temperature", "Zone B"},
  {"MULTI_HUMID_2", "humidity", "Zone B"},
  {"MULTI_AIR_1", "air_quality", "Central"},
  {"MULTI_LIGHT_1", "light", "Window"}
};

unsigned long lastReading = 0;
const unsigned long readingInterval = 45000; // 45 seconds

void setup() {
  Serial.begin(115200);
  
  // Initialize sensors
  dht1.begin();
  dht2.begin();
  pinMode(MQ135_PIN, INPUT);
  pinMode(LDR_PIN, INPUT);
  pinMode(VIBRATION_PIN, INPUT);
  
  // Connect to WiFi with IPv6 support
  WiFi.enableIPv6();
  WiFi.begin(ssid, password);
  
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    Serial.print(".");
  }
  
  Serial.println();
  Serial.println("WiFi connected!");
  Serial.print("IPv4: ");
  Serial.println(WiFi.localIP());
  Serial.print("IPv6: ");
  Serial.println(WiFi.localIPv6());
  
  // Register all sensors
  registerSensors();
}

void loop() {
  if (millis() - lastReading >= readingInterval) {
    if (WiFi.status() == WL_CONNECTED) {
      readAllSensors();
    } else {
      Serial.println("WiFi disconnected, attempting reconnection...");
      WiFi.reconnect();
    }
    lastReading = millis();
  }
  
  delay(1000);
}

void registerSensors() {
  HTTPClient http;
  
  for (int i = 0; i < sizeof(sensors)/sizeof(sensors[0]); i++) {
    http.begin(String(serverURL) + "/api/sensors/register");
    http.addHeader("Content-Type", "application/json");
    
    StaticJsonDocument<300> doc;
    doc["device_id"] = sensors[i].deviceID;
    doc["name"] = sensors[i].sensorType + " Sensor - " + sensors[i].location;
    doc["sensor_type"] = sensors[i].sensorType;
    doc["location"] = sensors[i].location;
    
    String payload;
    serializeJson(doc, payload);
    
    int httpCode = http.POST(payload);
    Serial.printf("Registered %s: %d\n", sensors[i].deviceID.c_str(), httpCode);
    
    http.end();
    delay(500); // Prevent overwhelming the server
  }
}

void readAllSensors() {
  Serial.println("=== Reading All Sensors ===");
  
  // Read DHT sensors
  float temp1 = dht1.readTemperature();
  float humid1 = dht1.readHumidity();
  float temp2 = dht2.readTemperature();
  float humid2 = dht2.readHumidity();
  
  // Read analog sensors
  int airQualityRaw = analogRead(MQ135_PIN);
  float airQuality = map(airQualityRaw, 0, 4095, 0, 500);
  
  int lightRaw = analogRead(LDR_PIN);
  float lightLevel = map(lightRaw, 0, 4095, 0, 1000);
  
  // Send readings
  if (!isnan(temp1)) sendReading(sensors[0].deviceID, temp1, "°C");
  if (!isnan(humid1)) sendReading(sensors[1].deviceID, humid1, "%");
  if (!isnan(temp2)) sendReading(sensors[2].deviceID, temp2, "°C");
  if (!isnan(humid2)) sendReading(sensors[3].deviceID, humid2, "%");
  
  sendReading(sensors[4].deviceID, airQuality, "AQI");
  sendReading(sensors[5].deviceID, lightLevel, "lux");
  
  Serial.println("=== All readings sent ===");
}

void sendReading(String deviceID, float value, String unit) {
  HTTPClient http;
  http.begin(String(serverURL) + "/api/readings");
  http.addHeader("Content-Type", "application/json");
  
  StaticJsonDocument<200> doc;
  doc["device_id"] = deviceID;
  doc["value"] = value;
  doc["unit"] = unit;
  doc["quality"] = determineQuality(deviceID, value);
  
  String payload;
  serializeJson(doc, payload);
  
  int httpCode = http.POST(payload);
  
  Serial.printf("%s: %.2f%s (%d)\n", deviceID.c_str(), value, unit.c_str(), httpCode);
  
  http.end();
  delay(200); // Small delay between requests
}

String determineQuality(String deviceID, float value) {
  if (deviceID.indexOf("TEMP") != -1) {
    return (value >= 18 && value <= 26) ? "good" : "warning";
  } else if (deviceID.indexOf("HUMID") != -1) {
    return (value >= 30 && value <= 70) ? "good" : "warning";
  } else if (deviceID.indexOf("AIR") != -1) {
    return (value <= 100) ? "good" : (value <= 200) ? "warning" : "critical";
  }
  return "good";
}