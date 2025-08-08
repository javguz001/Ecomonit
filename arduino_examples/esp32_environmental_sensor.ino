/*
 * ESP32 Environmental Monitoring Sensor
 * Connects to WiFi and sends sensor data via HTTP to monitoring system
 * Supports IPv6 connectivity for IoT networks
 */

#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <DHT.h>

// WiFi credentials
const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// Server configuration
const char* serverURL = "http://your-replit-app.replit.app";
const char* apiEndpoint = "/api/readings";

// Sensor configuration
#define DHT_PIN 2
#define DHT_TYPE DHT22
#define MQ135_PIN A0  // Air quality sensor analog pin
#define LED_PIN 13    // Status LED

// Device configuration
const char* deviceID = "ESP32_001";  // Unique device identifier
const char* location = "Office Room C";

// Initialize DHT sensor
DHT dht(DHT_PIN, DHT_TYPE);

// Global variables
unsigned long lastReading = 0;
const unsigned long readingInterval = 30000;  // 30 seconds
bool isConnected = false;

void setup() {
  Serial.begin(115200);
  
  // Initialize pins
  pinMode(LED_PIN, OUTPUT);
  pinMode(MQ135_PIN, INPUT);
  
  // Initialize sensors
  dht.begin();
  
  // Connect to WiFi
  connectToWiFi();
  
  // Register device with server
  registerDevice();
  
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
  if (millis() - lastReading >= readingInterval && isConnected) {
    readAndSendSensorData();
    lastReading = millis();
  }
  
  delay(1000);
}

void connectToWiFi() {
  Serial.print("Connecting to WiFi");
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
    Serial.print("IPv6 address: ");
    Serial.println(WiFi.localIPv6());
  } else {
    Serial.println();
    Serial.println("WiFi connection failed!");
  }
}

void registerDevice() {
  if (WiFi.status() != WL_CONNECTED) return;
  
  HTTPClient http;
  http.begin(String(serverURL) + "/api/sensors/register");
  http.addHeader("Content-Type", "application/json");
  
  // Create registration JSON
  StaticJsonDocument<200> doc;
  doc["device_id"] = deviceID;
  doc["name"] = "ESP32 Environmental Sensor";
  doc["location"] = location;
  doc["sensor_types"] = "temperature,humidity,air_quality";
  
  String jsonString;
  serializeJson(doc, jsonString);
  
  int httpResponseCode = http.POST(jsonString);
  
  if (httpResponseCode == 200 || httpResponseCode == 201) {
    Serial.println("Device registered successfully");
  } else {
    Serial.print("Device registration failed: ");
    Serial.println(httpResponseCode);
  }
  
  http.end();
}

void readAndSendSensorData() {
  // Read DHT22 sensor
  float temperature = dht.readTemperature();
  float humidity = dht.readHumidity();
  
  // Read air quality sensor (MQ-135)
  int airQualityRaw = analogRead(MQ135_PIN);
  float airQuality = map(airQualityRaw, 0, 4095, 0, 500); // Convert to AQI scale
  
  // Check if readings are valid
  if (isnan(temperature) || isnan(humidity)) {
    Serial.println("Failed to read from DHT sensor!");
    return;
  }
  
  // Send temperature reading
  sendSensorReading("temperature", temperature, "°C");
  delay(100);
  
  // Send humidity reading
  sendSensorReading("humidity", humidity, "%");
  delay(100);
  
  // Send air quality reading
  sendSensorReading("air_quality", airQuality, "AQI");
  delay(100);
  
  // Print readings to serial
  Serial.println("--- Sensor Readings ---");
  Serial.printf("Temperature: %.2f°C\n", temperature);
  Serial.printf("Humidity: %.2f%%\n", humidity);
  Serial.printf("Air Quality: %.2f AQI\n", airQuality);
  Serial.println("Readings sent to server");
}

void sendSensorReading(String sensorType, float value, String unit) {
  if (WiFi.status() != WL_CONNECTED) return;
  
  HTTPClient http;
  http.begin(String(serverURL) + apiEndpoint);
  http.addHeader("Content-Type", "application/json");
  
  // Create JSON payload
  StaticJsonDocument<200> doc;
  doc["device_id"] = String(deviceID) + "_" + sensorType.toUpperCase();
  doc["value"] = value;
  doc["unit"] = unit;
  doc["quality"] = getQualityLevel(sensorType, value);
  
  String jsonString;
  serializeJson(doc, jsonString);
  
  int httpResponseCode = http.POST(jsonString);
  
  if (httpResponseCode == 201) {
    Serial.printf("%s reading sent successfully\n", sensorType.c_str());
  } else {
    Serial.printf("Failed to send %s reading: %d\n", sensorType.c_str(), httpResponseCode);
  }
  
  http.end();
}

String getQualityLevel(String sensorType, float value) {
  if (sensorType == "temperature") {
    if (value < 18 || value > 26) return "warning";
    if (value < 15 || value > 30) return "critical";
    return "good";
  }
  else if (sensorType == "humidity") {
    if (value < 30 || value > 70) return "warning";
    if (value < 20 || value > 80) return "critical";
    return "good";
  }
  else if (sensorType == "air_quality") {
    if (value > 100) return "warning";
    if (value > 200) return "critical";
    return "good";
  }
  return "good";
}

// Function to handle WiFi events
void onWiFiEvent(WiFiEvent_t event) {
  switch (event) {
    case WIFI_EVENT_STA_GOT_IP:
      Serial.println("WiFi connected");
      Serial.print("IP address: ");
      Serial.println(WiFi.localIP());
      break;
    case WIFI_EVENT_STA_GOT_IP6:
      Serial.print("IPv6 address: ");
      Serial.println(WiFi.localIPv6());
      break;
    case WIFI_EVENT_STA_DISCONNECTED:
      Serial.println("WiFi disconnected");
      break;
    default:
      break;
  }
}