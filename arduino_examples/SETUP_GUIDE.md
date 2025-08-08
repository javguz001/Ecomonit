# Arduino ESP32 Setup Guide for Environmental Monitoring

This guide explains how to connect virtual or real Arduino sensors to your environmental monitoring system.

## Requirements

- ESP32 development board
- Arduino IDE with ESP32 support
- Required libraries (install via Arduino Library Manager)
- WiFi connection
- Environmental sensors (DHT22, MQ-135, etc.)

## Library Dependencies

Install these libraries in Arduino IDE:

```
1. WiFi (ESP32 Core)
2. HTTPClient (ESP32 Core)  
3. ArduinoJson (by Benoit Blanchon)
4. DHT sensor library (by Adafruit)
```

## Hardware Setup

### Basic Temperature & Humidity Sensor
```
ESP32 Pin    ->    DHT22 Sensor
3.3V         ->    VCC
GND          ->    GND
GPIO 2       ->    DATA
```

### Air Quality Sensor
```
ESP32 Pin    ->    MQ-135 Sensor
3.3V         ->    VCC
GND          ->    GND
A0           ->    AOUT (Analog Output)
```

### Status LED
```
ESP32 Pin    ->    LED
GPIO 13      ->    Anode (+ leg)
GND          ->    Cathode (- leg) through 220Ω resistor
```

## Software Setup

### 1. Configure WiFi and Server Settings

In your Arduino sketch, update these variables:

```cpp
const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";
const char* serverURL = "http://your-replit-app.replit.app";
```

### 2. Set Device Configuration

Each sensor needs a unique device ID:

```cpp
const char* deviceID = "ESP32_001";  // Make this unique for each device
const char* location = "Office Room A";
```

### 3. Upload the Code

1. Select your ESP32 board in Arduino IDE
2. Choose the correct COM port
3. Upload the sketch

## API Endpoints Used

Your Arduino will communicate with these endpoints:

### Device Registration
```
POST /api/sensors/register
Content-Type: application/json

{
  "device_id": "ESP32_001_TEMP",
  "name": "ESP32 Temperature Sensor",
  "sensor_type": "temperature",
  "location": "Office Room A"
}
```

### Send Sensor Data
```
POST /api/readings
Content-Type: application/json

{
  "device_id": "ESP32_001_TEMP",
  "value": 23.5,
  "unit": "°C",
  "quality": "good"
}
```

### Check Sensor Status
```
GET /api/sensors/status
```

## Supported Sensor Types

The system recognizes these sensor types:

- `temperature` - Temperature sensors (°C)
- `humidity` - Humidity sensors (%)
- `air_quality` - Air quality sensors (AQI)
- `light` - Light sensors (lux)
- `pressure` - Pressure sensors (hPa)

## Quality Levels

The Arduino code automatically determines quality based on readings:

- `good` - Normal operating range
- `warning` - Outside normal range but not critical
- `critical` - Dangerous levels requiring attention

## IPv6 Support

For IPv6 networks, the ESP32 code includes:

```cpp
WiFi.enableIPv6();
Serial.println(WiFi.localIPv6());
```

## Troubleshooting

### Common Issues

1. **WiFi Connection Failed**
   - Check SSID and password
   - Ensure 2.4GHz network (ESP32 doesn't support 5GHz)
   - Check signal strength

2. **Sensor Registration Failed**
   - Verify server URL is correct
   - Check internet connectivity
   - Ensure unique device IDs

3. **Data Not Appearing**
   - Check device is registered first
   - Verify API endpoint URLs
   - Check server logs for errors

4. **Sensor Readings Invalid**
   - Check wiring connections
   - Verify sensor power supply
   - Allow sensors to warm up

### Testing Arduino Connection

Use the Serial Monitor (115200 baud) to see debug output:

```
Connecting to WiFi...
WiFi connected!
IP address: 192.168.1.100
IPv6 address: fe80::...
Device registered successfully
--- Sensor Readings ---
Temperature: 23.45°C
Humidity: 45.67%
Air Quality: 87.50 AQI
Readings sent to server
```

## Multiple Sensors

For multiple sensors, create separate device IDs:

```cpp
// Temperature sensor
const char* tempDeviceID = "ESP32_001_TEMP";

// Humidity sensor  
const char* humidDeviceID = "ESP32_001_HUMID";

// Air quality sensor
const char* airDeviceID = "ESP32_001_AIR";
```

## Virtual Sensor Simulation

To test without physical sensors, you can simulate readings:

```cpp
// Simulate temperature reading
float temperature = 20.0 + random(-5, 10);  // 15-30°C range

// Simulate humidity reading  
float humidity = 50.0 + random(-20, 20);    // 30-70% range

// Send simulated data
sendSensorReading("temperature", temperature, "°C");
```

## Next Steps

1. Upload and test one of the example sketches
2. Monitor the Serial output for connection status
3. Check your web dashboard for new sensor data
4. Set up multiple sensors for comprehensive monitoring
5. Customize thresholds and alerts as needed

Your sensors will now automatically register themselves and start sending data to your monitoring system!