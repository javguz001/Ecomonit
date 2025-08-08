/*
 * ESP32 Environmental Monitoring Sensor - Wokwi Compatible
 * Fixed version for Arduino core compatibility
 */

#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <DHT.h>

// WiFi credentials - Update these for your network
const char* ssid = "Wokwi-GUEST";  // Default Wokwi WiFi
const char* password = "";         // No password for Wokwi-GUEST

// Server configuration - Update with your Replit app URL
const char* serverURL = "https://d5b88f0c-f3dc-44ae-b844-0e00c8d6dd02-00-1ujr18hhspdxt.picard.replit.dev";
const char* apiEndpoint = "/api/readings";

// Sensor configuration
#define DHT_PIN 2
#define DHT_TYPE DHT22
#define MQ135_PIN A0  // Air quality sensor analog pin
#define LED_PIN 13    // Status LED

// Device configuration
const char* deviceID = "WOKWI_ESP32_001";
const char* location = "Virtual Lab";

// Initialize DHT sensor
DHT dht(DHT_PIN, DHT_TYPE);

// Global variables
unsigned long lastReading = 0;
const unsigned long readingInterval = 30000;  // 30 seconds
bool isConnected = false;
bool isRegistered = false;

void setup() {
  Serial.begin(115200);
  Serial.println("Starting ESP32 Environmental Sensor...");
  
  // Initialize pins
  pinMode(LED_PIN, OUTPUT);
  pinMode(MQ135_PIN, INPUT);
  
  // Initialize sensors
  dht.begin();
  delay(2000); // Give DHT sensor time to initialize
  
  // Connect to WiFi
  connectToWiFi();
  
  // Register device with server
  if (isConnected) {
    registerDevice();
  }
  
  Serial.println("ESP32 Environmental Sensor Ready");
}

void loop() {
  // Check WiFi connection
  if (WiFi.status() != WL_CONNECTED) {
    isConnected = false;
    digitalWrite(LED_PIN, LOW);
    connectToWiFi();
  } else {
    isConnected = true;
    digitalWrite(LED_PIN, HIGH);
  }
  
  // Send sensor readings at interval
  if (millis() - lastReading >= readingInterval && isConnected && isRegistered) {
    readAndSendSensorData();
    lastReading = millis();
  }
  
  delay(1000);
}

void connectToWiFi() {
  Serial.print("Connecting to WiFi: ");
  Serial.println(ssid);
  WiFi.begin(ssid, password);
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(1000);
    Serial.print(".");
    attempts++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println();
    Serial.println("WiFi connected!");
    Serial.print("IP address: ");
    Serial.println(WiFi.localIP());
    isConnected = true;
  } else {
    Serial.println();
    Serial.println("WiFi connection failed!");
    isConnected = false;
  }
}

void registerDevice() {
  if (!isConnected) return;
  
  Serial.println("Registering device with server...");
  
  // Register temperature sensor
  registerSensor("temperature", "Temperature Sensor");
  delay(500);
  
  // Register humidity sensor  
  registerSensor("humidity", "Humidity Sensor");
  delay(500);
  
  // Register air quality sensor
  registerSensor("air_quality", "Air Quality Sensor");
  delay(500);
  
  isRegistered = true;
  Serial.println("Device registration complete");
}

void registerSensor(String sensorType, String sensorName) {
  HTTPClient http;
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS); // Handle redirects
  http.begin(String(serverURL) + "/api/sensors/register");
  http.addHeader("Content-Type", "application/json");
  
  // Create registration JSON
  StaticJsonDocument<300> doc;
  doc["device_id"] = String(deviceID) + "_" + sensorType;
  doc["name"] = sensorName + " - " + location;
  doc["sensor_type"] = sensorType;
  doc["location"] = location;
  
  String jsonString;
  serializeJson(doc, jsonString);
  
  int httpResponseCode = http.POST(jsonString);
  
  if (httpResponseCode >= 200 && httpResponseCode < 300) {
    Serial.printf("✓ Registered %s sensor successfully (HTTP %d)\n", sensorType.c_str(), httpResponseCode);
  } else {
    Serial.printf("✗ Failed to register %s sensor: HTTP %d\n", sensorType.c_str(), httpResponseCode);
  }
  
  http.end();
}

void readAndSendSensorData() {
  Serial.println("--- Reading Sensors ---");
  
  // Read DHT22 sensor
  float temperature = dht.readTemperature();
  float humidity = dht.readHumidity();
  
  // Read air quality sensor (MQ-135)
  int airQualityRaw = analogRead(MQ135_PIN);
  float airQuality = map(airQualityRaw, 0, 4095, 0, 500); // Convert to AQI scale
  
  // Check if DHT readings are valid
  if (isnan(temperature) || isnan(humidity)) {
    Serial.println("DHT sensor read failed - checking sensor connection...");
    return; // Skip this cycle if sensor fails
  }
  
  // Send temperature reading
  sendSensorReading("temperature", temperature, "°C");
  delay(200);
  
  // Send humidity reading
  sendSensorReading("humidity", humidity, "%");
  delay(200);
  
  // Send air quality reading
  sendSensorReading("air_quality", airQuality, "AQI");
  delay(200);
  
  // Print readings to serial
  Serial.printf("Temperature: %.2f°C\n", temperature);
  Serial.printf("Humidity: %.2f%%\n", humidity);
  Serial.printf("Air Quality: %.2f AQI\n", airQuality);
  Serial.println("Readings sent to server");
}

void sendSensorReading(String sensorType, float value, String unit) {
  if (!isConnected) return;
  
  HTTPClient http;
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS); // Handle redirects
  http.begin(String(serverURL) + apiEndpoint);
  http.addHeader("Content-Type", "application/json");
  
  // Create device ID by concatenating deviceID + "_" + sensor type in uppercase
  String upperSensorType = sensorType;
  upperSensorType.toUpperCase();
  String fullDeviceID = String(deviceID) + "_" + upperSensorType;
  
  // Create JSON payload
  StaticJsonDocument<200> doc;
  doc["device_id"] = fullDeviceID;
  doc["value"] = value;
  doc["unit"] = unit;
  doc["quality"] = getQualityLevel(sensorType, value);
  
  String jsonString;
  serializeJson(doc, jsonString);
  
  int httpResponseCode = http.POST(jsonString);
  
  if (httpResponseCode >= 200 && httpResponseCode < 300) {
    Serial.printf("✓ %s reading sent successfully (HTTP %d)\n", sensorType.c_str(), httpResponseCode);
  } else {
    Serial.printf("✗ Failed to send %s reading: HTTP %d\n", sensorType.c_str(), httpResponseCode);
  }
  
  http.end();
}

String getQualityLevel(String sensorType, float value) {
  if (sensorType == "temperature") {
    if (value >= 18 && value <= 26) return "good";
    if (value >= 15 && value <= 30) return "warning";
    return "critical";
  }
  else if (sensorType == "humidity") {
    if (value >= 30 && value <= 70) return "good";
    if (value >= 20 && value <= 80) return "warning";
    return "critical";
  }
  else if (sensorType == "air_quality") {
    if (value <= 100) return "good";
    if (value <= 200) return "warning";
    return "critical";
  }
  return "good";
}