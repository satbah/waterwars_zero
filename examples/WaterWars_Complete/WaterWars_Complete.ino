/*
  WaterWars_Complete.ino - Complete IoT water monitoring system
  
  This example demonstrates the complete WaterWars system integrating:
  - LoRa communication for long-range wireless data transmission
  - WiFi connectivity for internet reporting (Gateway mode only)
  - Water level monitoring using A0221AM ultrasonic sensor
  - LED visual feedback for system status
  
  Operating Modes:
  - Sensor Node: Sends water level data via LoRa every 5 seconds
  - Gateway Node: Receives LoRa data and forwards to HTTP server
  
  Define WATERWARS_GATEWAY to enable gateway mode:
  #define WATERWARS_GATEWAY
  
  The system provides:
  1. Real-time water level monitoring
  2. LoRa communication between nodes
  3. WiFi reporting to cloud servers (Gateway mode only)
  4. Visual status indication via LED
  5. Serial interface for monitoring and control
  
  Hardware Requirements:
  - ESP32 development board
  - SX1262 LoRa module
  - A0221AM ultrasonic water level sensor (sensor nodes)
  - Onboard LED (GPIO 35)
  
  Pin Connections:
  LoRa SX1262:
    CS -> GPIO 8, SCK -> GPIO 9, MOSI -> GPIO 10, MISO -> GPIO 11
    RESET -> GPIO 12, BUSY -> GPIO 13, DIO1 -> GPIO 14
  
  Water Sensor A0221AM:
    RX -> GPIO 6, TX -> GPIO 7, ECHO -> GPIO 5
  
  LED:
    Onboard LED -> GPIO 35
  
  Created for Water Wars project
*/

// Configuration
// Configuration - Uncomment for Gateway mode
// #define WATERWARS_GATEWAY

// node ID for sensor nodes
#define NODE_ID "WW003"
// Gateway ID configuration (only used in gateway mode)
#define GATEWAY_ID "WWG99"

// Uncomment to send data even if sensor is not ready
#define SEND_NOTREADY 1 // or 0 to disable (no data sent if sensor not ready)

// Deep sleep configuration (sensor nodes only)
#ifndef WATERWARS_GATEWAY
#define ENABLE_DEEP_SLEEP
const unsigned long DEEP_SLEEP_DURATION = 60 * 1000000; // 1 minute in microseconds (1-10 minutes configurable)
// Alternative sleep durations:
// const unsigned long DEEP_SLEEP_DURATION = 300 * 1000000; // 5 minutes
// const unsigned long DEEP_SLEEP_DURATION = 600 * 1000000; // 10 minutes

// RTC memory variable to track sleep cycles
RTC_DATA_ATTR int sleepCycleCount = 0;
#endif

#include "LoRaComm.h"
#include "OnboardLED.h"
#ifndef WATERWARS_GATEWAY
#include "A0221AM.h"
#else
#include "WiFiConnection.h"
#endif

// Create instances
LoRaComm lora;
OnboardLED led;
#ifndef WATERWARS_GATEWAY
A0221AM waterSensor;
#else
WiFiConnection wifi;
#endif


// Timing variables
unsigned long lastWaterMeasurement = 0;
unsigned long lastLoRaTransmission = 0;
unsigned long lastWiFiReport = 0;
unsigned long lastStatusUpdate = 0;

const unsigned long WATER_MEASUREMENT_INTERVAL = 2000;  // 2 seconds
const unsigned long LORA_TRANSMISSION_INTERVAL = 5000;  // 5 seconds for water data transmission
const unsigned long STATUS_UPDATE_INTERVAL = 5000;     // 5 seconds

// System status
bool loraReady = false;
bool wifiReady = false;
bool sensorReady = false;

// Water data
struct WaterData {
  float distance;           // Distance to water surface (mm)
  float waterLevel;         // Water level (mm)
  float percentage;         // Water level percentage
  unsigned long timestamp;  // Measurement timestamp
  bool valid;              // Data validity
};

WaterData currentWaterData;

// Statistics
uint32_t waterMeasurements = 0;
uint32_t loraTransmissions = 0;
uint32_t wifiReports = 0;
uint32_t systemErrors = 0;

// HTTP reporting endpoints
const char* WATER_DATA_URL = "http://waterwars.kaz.ac/api/water-data";
const char* STATUS_URL = "http://waterwars.kaz.ac/api/node-status";

// Function prototypes
void initializeSystem();
void updateWaterMeasurement();
void updateLoRaTransmission();
void updateLoRaReceive();
void updateWiFiReporting();
void updateSystemStatus();
void handleSerialCommands();
void onLoRaDataReceived(const String& data, float rssi, float snr);
void onLoRaTransmissionComplete(bool success, int16_t state);
void reportWaterDataToServer();
void reportSystemStatusToServer();
String createWaterDataJSON();
String createStatusJSON();
void printSystemStatus();
#ifndef WATERWARS_GATEWAY
#ifdef ENABLE_DEEP_SLEEP
void performOneShotMeasurementAndTransmission();
void enterDeepSleep();
#endif
#endif

void setup() {
  Serial.begin(115200);
  delay(100); // Short delay for serial initialization
  
  Serial.println(F("WaterWars Complete IoT System"));
  Serial.println(F("============================"));
  Serial.print(F("Node ID: "));
  Serial.println(NODE_ID);
  
#ifndef WATERWARS_GATEWAY
  // Sensor node with deep sleep
  #ifdef ENABLE_DEEP_SLEEP
  sleepCycleCount++;
  Serial.print(F("Wake-up cycle: "));
  Serial.println(sleepCycleCount);
  Serial.print(F("Sleep duration: "));
  Serial.print(DEEP_SLEEP_DURATION / 1000000);
  Serial.println(F(" seconds"));
  #endif
#endif
  
  // Initialize LED first for status indication
  if (!led.begin()) {
    Serial.println(F("LED initialization failed!"));
  } else {
    // led.setBlink(BLINK_SLOW); // System starting
  }
  
  // Initialize all subsystems
  initializeSystem();
  
  // Show final status
  updateSystemStatus();
  printSystemStatus();
  
#ifndef WATERWARS_GATEWAY
  #ifdef ENABLE_DEEP_SLEEP
  // Sensor node: One-shot mode with deep sleep
  Serial.println(F("Starting one-shot measurement and transmission..."));
  performOneShotMeasurementAndTransmission();
  // for (int i = 0; i < 100; i++) {
  //   updateLoRaReceive(); // Ensure any incoming data is processed before sleep
  //   delay(10); // Wait a moment for serial output
  // }
  enterDeepSleep();
  #else
  // Sensor node: Continuous mode
  Serial.println(F("System initialization complete - Continuous mode"));
  Serial.println(F("Commands: 'status', 'water', 'lora', 'help'"));
  Serial.println();
  #endif
#else
  // Gateway node: Always continuous mode
  Serial.println(F("System initialization complete - Gateway mode"));
  Serial.println(F("Commands: 'status', 'lora', 'wifi', 'help'"));
  Serial.println();
#endif
}

void loop() {
  // Update all subsystems
  led.update();
  
// --- センサーデバイスでもLoRa受信処理を有効化 ---
#ifndef WATERWARS_GATEWAY
  #ifndef ENABLE_DEEP_SLEEP
  // Sensor node: Continuous mode (no deep sleep)
  updateWaterMeasurement();
  updateLoRaTransmission();
  updateLoRaReceive(); // ★追加: センサーデバイスでも受信処理
  #endif
#else
  // Gateway node: receive LoRa data and forward via HTTP
  updateLoRaReceive();
  updateWiFiReporting();
#endif

  // Update system status
  if (millis() - lastStatusUpdate > STATUS_UPDATE_INTERVAL) {
    updateSystemStatus();
    lastStatusUpdate = millis();
  }
  
  // Handle user commands
  handleSerialCommands();
  
  delay(10);
}

void initializeSystem() {
  Serial.println(F("Initializing subsystems..."));
  
#ifndef WATERWARS_GATEWAY
  // Sensor node: Initialize water level sensor
  Serial.println(F("Mode: Sensor Node"));
  Serial.println(F("Initializing water level sensor..."));
  if (waterSensor.begin()) {
    sensorReady = true;
    waterSensor.setTankHeight(2000.0); // 2 meter tank height
    waterSensor.setMaxDistance(2500.0); // 2.5 meter max range
    waterSensor.setMinDistance(50.0);   // 5 cm min range
    Serial.println(F("Water sensor initialized successfully"));
  } else {
    Serial.println(F("Water sensor initialization failed"));
    systemErrors++;
  }
#else
  // Gateway node: Initialize WiFi
  Serial.println(F("Mode: Gateway Node"));
  Serial.println(F("Initializing WiFi..."));
  if (wifi.begin()) {
    Serial.println(F("Attempting WiFi connection..."));
    if (wifi.connect()) {
      wifiReady = true;
      Serial.println(F("WiFi connected successfully"));
      Serial.print(F("IP Address: "));
      Serial.println(wifi.getIPAddress());
    } else {
      Serial.println(F("WiFi connection failed"));
      systemErrors++;
    }
  } else {
    Serial.println(F("WiFi initialization failed"));
    systemErrors++;
  }
#endif

  // Initialize LoRa for both modes
  Serial.println(F("Initializing LoRa communication..."));
  // freq: 928MHz, BW: 250kHz, SF: 11, CR: 4/5
  // if (lora.begin(928.0, 250.0, 11, 5)) {
  if (lora.begin(928.0, 125.0, 11, 5)) {
    loraReady = true;
    lora.setDataReceivedCallback(onLoRaDataReceived);
    lora.setTransmissionCompleteCallback(onLoRaTransmissionComplete);
    
    if (!lora.startReceive()) {
      Serial.println(F("Failed to start LoRa receive mode"));
      systemErrors++;
    } else {
      Serial.println(F("LoRa initialized and listening"));
    }
  } else {
    Serial.println(F("LoRa initialization failed"));
    systemErrors++;
  }

  // Initialize water data structure
  currentWaterData.distance = 0.0;
  currentWaterData.waterLevel = 0.0;
  currentWaterData.percentage = 0.0;
  currentWaterData.timestamp = 0;
  currentWaterData.valid = false;
}

void updateWaterMeasurement() {
#ifndef WATERWARS_GATEWAY
  if (!sensorReady) return;
  
  if (millis() - lastWaterMeasurement > WATER_MEASUREMENT_INTERVAL) {
    MeasurementResult result = waterSensor.measureDistance();
    waterMeasurements++;
    
    if (result.status == MEASUREMENT_SUCCESS) {
      currentWaterData.distance = result.distance;
      currentWaterData.waterLevel = waterSensor.getWaterLevel();
      currentWaterData.percentage = waterSensor.getWaterLevelPercentage();
      currentWaterData.timestamp = millis();
      currentWaterData.valid = true;
      
      // Debug output (every 10 measurements)
      if (waterMeasurements % 10 == 0) {
        Serial.print(F("[Water] Level: "));
        Serial.print(currentWaterData.waterLevel, 1);
        Serial.print(F(" mm ("));
        Serial.print(currentWaterData.percentage, 1);
        Serial.println(F("%)"));
      }
    } else {
      currentWaterData.valid = false;
      systemErrors++;
      Serial.println(F("[Water] Measurement failed"));
    }
    
    lastWaterMeasurement = millis();
  }
#endif
}

void updateLoRaCommunication() {
  if (!loraReady) return;
  
  // Handle incoming LoRa data
  lora.handleIncomingData();
  
  // Send periodic data
  if (lora.getState() == LORA_IDLE && 
      (millis() - lastLoRaTransmission) > LORA_TRANSMISSION_INTERVAL) {
    
    if (currentWaterData.valid) {
      String message = "{\"node\":\"" + String(NODE_ID) + 
                      "\",\"water_level\":" + String(currentWaterData.waterLevel, 1) +
                      ",\"percentage\":" + String(currentWaterData.percentage, 1) +
                      ",\"timestamp\":" + String(currentWaterData.timestamp) + "}";
      
      Serial.print(F("[LoRa] Sending: "));
      Serial.println(message);
      
      if (lora.sendData(message)) {
        loraTransmissions++;
        lastLoRaTransmission = millis();
      } else {
        systemErrors++;
        Serial.println(F("[LoRa] Send failed"));
      }
    }
  }
}

// Sensor node: Transmit water data via LoRa every 5 seconds
void updateLoRaTransmission() {
#ifndef WATERWARS_GATEWAY
  if (!loraReady) return;
  
  // Send water data every 5 seconds
  if (lora.getState() == LORA_IDLE && 
      (millis() - lastLoRaTransmission) > LORA_TRANSMISSION_INTERVAL) {
    
    if (currentWaterData.valid) {
      String message = "{\"node\":\"" + String(NODE_ID) + 
                      "\",\"water_level\":" + String(currentWaterData.waterLevel, 1) +
                      ",\"percentage\":" + String(currentWaterData.percentage, 1) +
                      ",\"distance\":" + String(currentWaterData.distance, 1) +
                      ",\"timestamp\":" + String(currentWaterData.timestamp) + "}";
      
      Serial.print(F("[LoRa] Transmitting water data: "));
      Serial.println(message);
      
      if (lora.sendData(message)) {
        loraTransmissions++;
        lastLoRaTransmission = millis();
        led.flashTimes(1, 50); // Quick flash for successful transmission
        // ★送信後に受信モードへ戻す
        lora.startReceive();
      } else {
        systemErrors++;
        Serial.println(F("[LoRa] Transmission failed"));
        led.flashTimes(3, 100); // Error flash
      }
    } else {
      Serial.println(F("[LoRa] No valid water data to transmit"));
    }
  }
#endif
}

// Gateway node: Receive LoRa data and handle
void updateLoRaReceive() {
  if (!loraReady) return;
  
  // Handle incoming LoRa data
  lora.handleIncomingData();
}

void updateWiFiReporting() {
#ifdef WATERWARS_GATEWAY
  if (!wifiReady) return;
  
  // Update WiFi connection status
  wifi.update();
  
  if (!wifi.isConnected()) {
    wifiReady = false;
    Serial.println(F("[WiFi] Connection lost, attempting reconnection..."));
    if (wifi.connect()) {
      wifiReady = true;
      Serial.println(F("[WiFi] Reconnected successfully"));
    }
    return;
  }
#endif
}

void updateSystemStatus() {
  // Update LED based on system status
  if (systemErrors > 10) {
    led.setBlink(BLINK_SOS); // Multiple errors
#ifndef WATERWARS_GATEWAY
  } else if (sensorReady && loraReady) {
    // Sensor node: All systems working
    if (currentWaterData.valid) {
      if (currentWaterData.percentage > 80) {
        led.setBlink(BLINK_FAST);     // High water level
      } else if (currentWaterData.percentage > 20) {
        led.setBlink(BLINK_HEARTBEAT); // Normal level
      } else {
        led.setBlink(BLINK_SLOW);     // Low water level
      }
    } else {
      led.setBlink(BLINK_NORMAL); // Systems ready, no valid data
    }
  } else {
    led.setBlink(BLINK_FAST); // Some systems not ready
  }
#else
  } else if (loraReady && wifiReady) {
    // Gateway node: LoRa and WiFi ready
    // led.setBlink(BLINK_HEARTBEAT); // Ready to receive and forward
  } else {
    led.setBlink(BLINK_FAST); // Some systems not ready
  }
  
  // Check WiFi connection status
  if (wifiReady && !wifi.isConnected()) {
    wifiReady = false;
    systemErrors++;
  }
#endif
}

void onLoRaDataReceived(const String& data, float rssi, float snr) {
  Serial.println(F("=== LoRa Data Received ==="));
  Serial.print(F("Data: "));
  Serial.println(data);
  Serial.print(F("RSSI: "));
  Serial.print(rssi);
  Serial.println(F(" dBm"));
  Serial.print(F("SNR: "));
  Serial.print(snr);
  Serial.println(F(" dB"));
  
  // Flash LED to indicate data received
  //led.flashTimes(2, 100);
  led.turnOn();
  
// --- 受信データは必ず表示する（センサーデバイス/ゲートウェイ共通）---
  Serial.println(F("[LoRaData] Received payload:"));
  Serial.println(data);
  Serial.print(F("[LoRaData] RSSI: "));
  Serial.print(rssi);
  Serial.print(F(" dBm, SNR: "));
  Serial.print(snr);
  Serial.println(F(" dB"));

#ifdef WATERWARS_GATEWAY
  // Gateway mode: Forward received data via HTTP
  if (wifiReady && data.indexOf("water_level") >= 0) {
    // Parse received LoRa data to extract water_level
    float waterLevel = 0.0;
    String sensorId = "S001"; // Default sensor ID
    
    // Simple JSON parsing for water_level
    int waterLevelStart = data.indexOf("\"water_level\":") + 14;
    if (waterLevelStart > 13) {
      int waterLevelEnd = data.indexOf(",", waterLevelStart);
      if (waterLevelEnd == -1) waterLevelEnd = data.indexOf("}", waterLevelStart);
      if (waterLevelEnd > waterLevelStart) {
        String waterLevelStr = data.substring(waterLevelStart, waterLevelEnd);
        waterLevel = waterLevelStr.toFloat();
      }
    }
    
    // Extract node ID if present
    int nodeStart = data.indexOf("\"node\":\"") + 8;
    if (nodeStart > 7) {
      int nodeEnd = data.indexOf("\"", nodeStart);
      if (nodeEnd > nodeStart) {
        sensorId = data.substring(nodeStart, nodeEnd);
      }
    }
    
    // Create server-expected JSON format
    String relayData = "{";
    relayData += "\"sensor_id\":\"" + sensorId + "\",";
    relayData += "\"gateway\":\"" + String(GATEWAY_ID) + "\",";
    relayData += "\"water_level\":" + String(waterLevel, 1) + ",";
    relayData += "\"temperature\":" + String(23.5, 1) + ","; // TODO: Add actual temperature
    relayData += "\"rssi\":" + String(rssi, 1) + ",";
    relayData += "\"snr\":" + String(snr, 1) + ",";
    relayData += "\"status\":\"normal\"";
    relayData += "}";
    
    Serial.print(F("[Gateway] Forwarding data to server: "));
    Serial.println(relayData);
    
    HTTPResponse response = wifi.httpPost(WATER_DATA_URL, relayData.c_str());
    if (response.success) {
      wifiReports++;
      Serial.println(F("[Gateway] Data forwarded successfully"));
      led.flashTimes(1, 50); // Success flash
    } else {
      systemErrors++;
      Serial.print(F("[Gateway] Forward failed: "));
      Serial.println(response.statusCode);
      led.flashTimes(5, 50); // Error flash
    }


    String res = "{";
    res += "\"id\":\"" + sensorId + "\","; // sensor id
    res += "\"status\":\"" + String(response.statusCode, DEC) + "\"";
    res += "\"rssi\":\"" + String(rssi, DEC) + "\",";
    res += "}";
    lora.sendData(res);
    Serial.print(F("[Gateway] Response: "));
    Serial.print(res);
    delay(5000);
  } else if (!wifiReady) {
    Serial.println(F("[Gateway] WiFi not ready, cannot forward data"));
  }
#else
  // Sensor mode: Just log received data (might be from other sensors)
  Serial.println(F("[Sensor] Received data from another node"));
#endif
  
  Serial.println(F("\n========================"));
  led.turnOff();
}

void onLoRaTransmissionComplete(bool success, int16_t state) {
  if (success) {
    led.turnOn();
    Serial.println(F("[LoRa] Transmission successful"));
    delay(50);
    led.turnOff();
    //led.flashTimes(1, 50);
  } else {
    Serial.print(F("[LoRa] Transmission failed: "));
    Serial.println(state);
    led.flashTimes(5, 50);
    systemErrors++;
  }
}

void reportWaterDataToServer() {
#ifdef WATERWARS_GATEWAY
  if (!currentWaterData.valid) return;
  
  String jsonData = createWaterDataJSON();
  HTTPResponse response = wifi.httpPost(WATER_DATA_URL, jsonData.c_str());
  
  if (response.success) {
    wifiReports++;
    Serial.println(F("[WiFi] Water data reported"));
  } else {
    systemErrors++;
    Serial.print(F("[WiFi] Report failed: "));
    Serial.println(response.statusCode);
  }
#endif
}

void reportSystemStatusToServer() {
#ifdef WATERWARS_GATEWAY
  String jsonData = createStatusJSON();
  HTTPResponse response = wifi.httpPost(STATUS_URL, jsonData.c_str());
  
  if (response.success) {
    Serial.println(F("[WiFi] Status reported"));
  } else {
    Serial.print(F("[WiFi] Status report failed: "));
    Serial.println(response.statusCode);
  }
#endif
}

String createWaterDataJSON() {
  String json = "{";
  json += "\"sensor_id\":\"" + String(NODE_ID) + "\",";
#ifndef WATERWARS_GATEWAY
  json += "\"water_level\":" + String(currentWaterData.waterLevel, 1) + ",";
  json += "\"temperature\":" + String(23.5, 1) + ","; // TODO: Add actual temperature sensor
#else
  json += "\"water_level\":" + String(0.0, 1) + ",";
  json += "\"temperature\":" + String(23.5, 1) + ",";
#endif
  json += "\"status\":\"normal\"";
  json += "}";
  return json;
}

String createStatusJSON() {
  String json = "{";
  json += "\"node_id\":\"" + String(NODE_ID) + "\",";
#ifdef WATERWARS_GATEWAY
  json += "\"mode\":\"gateway\",";
  json += "\"wifi_ready\":" + String(wifiReady ? "true" : "false") + ",";
#else
  json += "\"mode\":\"sensor\",";
  json += "\"sensor_ready\":" + String(sensorReady ? "true" : "false") + ",";
  json += "\"water_measurements\":" + String(waterMeasurements) + ",";
#endif
  json += "\"lora_ready\":" + String(loraReady ? "true" : "false") + ",";
  json += "\"lora_transmissions\":" + String(loraTransmissions) + ",";
  json += "\"wifi_reports\":" + String(wifiReports) + ",";
  json += "\"system_errors\":" + String(systemErrors) + ",";
  json += "\"uptime\":" + String(millis()) + ",";
  json += "\"free_heap\":" + String(ESP.getFreeHeap());
  json += "}";
  return json;
}

void handleSerialCommands() {
  if (Serial.available()) {
    String command = Serial.readStringUntil('\n');
    command.trim();
    command.toLowerCase();
    
    if (command == "status") {
      printSystemStatus();
    }
#ifndef WATERWARS_GATEWAY
    else if (command == "water") {
      Serial.println(F("\n=== Water Sensor Status ==="));
      waterSensor.printStatus();
      waterSensor.printLastMeasurement();
    }
#endif
    else if (command == "lora") {
      Serial.println(F("\n=== LoRa Status ==="));
      Serial.print(F("Ready: "));
      Serial.println(loraReady ? "YES" : "NO");
      Serial.print(F("State: "));
      Serial.println(lora.getState());
      Serial.print(F("Transmissions: "));
      Serial.println(loraTransmissions);
    }
#ifdef WATERWARS_GATEWAY
    else if (command == "wifi") {
      Serial.println(F("\n=== WiFi Status ==="));
      wifi.printStatus();
      Serial.print(F("Reports sent: "));
      Serial.println(wifiReports);
    }
#endif
    else if (command == "help") {
      Serial.println(F("\n=== Available Commands ==="));
      Serial.println(F("status - Show complete system status"));
#ifndef WATERWARS_GATEWAY
      Serial.println(F("water  - Show water sensor details"));
#endif
      Serial.println(F("lora   - Show LoRa communication details"));
#ifdef WATERWARS_GATEWAY
      Serial.println(F("wifi   - Show WiFi connection details"));
#endif
      Serial.println(F("help   - Show this help"));
      Serial.println(F("========================="));
    }
    else {
      Serial.println(F("Unknown command. Type 'help' for available commands."));
    }
  }
}

void printSystemStatus() {
  Serial.println(F("\n=== WaterWars System Status ==="));
  Serial.print(F("Node ID: "));
  Serial.println(NODE_ID);
#ifdef WATERWARS_GATEWAY
  Serial.println(F("Mode: Gateway Node"));
  Serial.print(F("Gateway ID: "));
  Serial.println(GATEWAY_ID);
#else
  Serial.println(F("Mode: Sensor Node"));
  #ifdef ENABLE_DEEP_SLEEP
  Serial.print(F("Power Mode: Deep Sleep ("));
  Serial.print(DEEP_SLEEP_DURATION / 1000000);
  Serial.println(F(" sec intervals)"));
  Serial.print(F("Current Cycle: "));
  Serial.println(sleepCycleCount);
  #else
  Serial.println(F("Power Mode: Continuous"));
  #endif
#endif
  Serial.print(F("Uptime: "));
  Serial.print(millis() / 1000);
  Serial.println(F(" seconds"));
  
  Serial.println(F("\nSubsystem Status:"));
#ifndef WATERWARS_GATEWAY
  Serial.print(F("  Water Sensor: "));
  Serial.println(sensorReady ? "READY" : "ERROR");
#endif
  Serial.print(F("  LoRa Comm:    "));
  Serial.println(loraReady ? "READY" : "ERROR");
#ifdef WATERWARS_GATEWAY
  Serial.print(F("  WiFi:         "));
  Serial.println(wifiReady ? "READY" : "ERROR");
#endif
  
#ifndef WATERWARS_GATEWAY
  if (currentWaterData.valid) {
    Serial.println(F("\nCurrent Water Data:"));
    Serial.print(F("  Distance:     "));
    Serial.print(currentWaterData.distance, 1);
    Serial.println(F(" mm"));
    Serial.print(F("  Water Level:  "));
    Serial.print(currentWaterData.waterLevel, 1);
    Serial.println(F(" mm"));
    Serial.print(F("  Percentage:   "));
    Serial.print(currentWaterData.percentage, 1);
    Serial.println(F("%"));
    Serial.print(F("  Last Update:  "));
    Serial.print((millis() - currentWaterData.timestamp) / 1000);
    Serial.println(F(" seconds ago"));
  }
#endif
  
  Serial.println(F("\nStatistics:"));
#ifndef WATERWARS_GATEWAY
  Serial.print(F("  Water Measurements: "));
  Serial.println(waterMeasurements);
#endif
  Serial.print(F("  LoRa Transmissions: "));
  Serial.println(loraTransmissions);
#ifdef WATERWARS_GATEWAY
  Serial.print(F("  WiFi Reports:       "));
  Serial.println(wifiReports);
#endif
  Serial.print(F("  System Errors:      "));
  Serial.println(systemErrors);
  
  Serial.print(F("Free Heap: "));
  Serial.println(ESP.getFreeHeap());
  Serial.println(F("==============================\n"));
}

#ifndef WATERWARS_GATEWAY
#ifdef ENABLE_DEEP_SLEEP
// One-shot measurement and transmission for deep sleep mode
void performOneShotMeasurementAndTransmission() {
  Serial.println(F("\n=== One-Shot Mode ==="));
  Serial.println(SEND_NOTREADY ? 
                 F("Sending data even if sensor is not ready") : 
                 F("Not sending data if sensor is not ready"));

  // Wait a moment for system to stabilize
  delay(1000);
  
  // Perform water measurement
  if (sensorReady || SEND_NOTREADY) {
    Serial.println(F("Measuring water level..."));
    
    // Take multiple measurements for accuracy
    int validMeasurements = 0;
    float totalDistance = 0;
    
    for (int i = 0; i < 3; i++) {
      MeasurementResult result = waterSensor.measureDistance();
      if (result.status == MEASUREMENT_SUCCESS) {
        totalDistance += result.distance;
        validMeasurements++;
        Serial.print(F("Measurement "));
        Serial.print(i + 1);
        Serial.print(F(": "));
        Serial.print(result.distance, 1);
        Serial.println(F(" mm"));
      } else {
        Serial.print(F("Measurement "));
        Serial.print(i + 1);
        Serial.println(F(": Failed"));
      }
      delay(500); // Wait between measurements
    }
    
    if (validMeasurements > 0 || SEND_NOTREADY) {
      // Calculate average
      float avgDistance = validMeasurements > 0 ? totalDistance / validMeasurements : -1.0;
      
      // Update water data structure
      currentWaterData.distance = avgDistance;
      currentWaterData.waterLevel = validMeasurements > 0 ? waterSensor.getWaterLevel() : -1.0;
      currentWaterData.percentage = waterSensor.getWaterLevelPercentage();
      currentWaterData.timestamp = millis();
      currentWaterData.valid = validMeasurements > 0 ? true : false;
      
      waterMeasurements++;
      
      Serial.print(F("Average distance: "));
      Serial.print(currentWaterData.distance, 1);
      Serial.println(F(" mm"));
      Serial.print(F("Water level: "));
      Serial.print(currentWaterData.waterLevel, 1);
      Serial.print(F(" mm ("));
      Serial.print(currentWaterData.percentage, 1);
      Serial.println(F("%)"));
      
      // Transmit data via LoRa
      if ((loraReady && currentWaterData.valid) || SEND_NOTREADY) {
        Serial.println(F("Transmitting data via LoRa..."));
        String message = "{\"node\":\"" + String(NODE_ID) + 
                        "\",\"cycle\":" + String(sleepCycleCount) +
                        ",\"water_level\":" + String(currentWaterData.waterLevel, 1) +
                        ",\"percentage\":" + String(currentWaterData.percentage, 1) +
                        ",\"distance\":" + String(currentWaterData.distance, 1) +
                        ",\"status\":" + (sensorReady ? "\"ok\"" : "\"error\"") +
                        ",\"timestamp\":" + String(currentWaterData.timestamp) + "}";
        Serial.print(F("Message: "));
        Serial.println(message);
        // Wait for LoRa to be ready
        int attempts = 0;
        while (lora.getState() != LORA_IDLE && attempts < 50) {
          delay(100);
          attempts++;
        }
        if (lora.sendData(message)) {
          Serial.println(F("Data transmission initiated..."));
          // Wait for transmission to complete
          unsigned long transmissionStart = millis();
          bool transmissionComplete = false;
          while ((millis() - transmissionStart) < 5000) { // 5 second timeout
            lora.handleIncomingData(); // This processes callbacks
            if (lora.getState() == LORA_IDLE) {
              transmissionComplete = true;
              break;
            }
            delay(10);
          }
          if (transmissionComplete) {
            loraTransmissions++;
            Serial.println(F("Transmission completed successfully"));
            // led.flashTimes(2, 200); // Success indication
            // --- 送信後に受信待機時間を設ける ---
            Serial.println(F("Waiting for LoRa downlink (response) ..."));
            lora.startReceive();
            //led.stopBlink();
            unsigned long waitStart = millis();
            while (millis() - waitStart < 8000) { // 8秒間受信待機
              lora.handleIncomingData();
              updateLoRaReceive();
              delay(10);
            }
            Serial.println(F("LoRa downlink wait finished."));
          } else {
            systemErrors++;
            Serial.println(F("Transmission timeout"));
            led.flashTimes(5, 100); // Error indication
          }
        } else {
          systemErrors++;
          Serial.println(F("Failed to initiate transmission"));
          led.flashTimes(5, 100); // Error indication
        }
      } else {
        Serial.println(F("LoRa not ready or no valid data"));
        systemErrors++;
      }
    } else {
      Serial.println(F("No valid measurements obtained"));
      systemErrors++;
      currentWaterData.valid = false;
    }
  } else {
    Serial.println(F("Water sensor not ready"));
    systemErrors++;
  }
  
  // Show final statistics
  Serial.println(F("\n=== Cycle Summary ==="));
  Serial.print(F("Sleep cycle: "));
  Serial.println(sleepCycleCount);
  Serial.print(F("Total measurements: "));
  Serial.println(waterMeasurements);
  Serial.print(F("Total transmissions: "));
  Serial.println(loraTransmissions);
  Serial.print(F("Total errors: "));
  Serial.println(systemErrors);
  
  // Wait a moment before sleep
  // delay(1000);
  
//   // Enter deep sleep
// #ifndef WATERWARS_GATEWAY
//   enterDeepSleep();
// #else
//   // Gateway mode stays awake
//   delay(5000);
// #endif
}

// Enter deep sleep mode
void enterDeepSleep() {
#ifndef WATERWARS_GATEWAY
  Serial.println(F("\n=== Entering Deep Sleep ==="));
  Serial.print(F("Sleep duration: "));
  Serial.print(DEEP_SLEEP_DURATION / 1000000);
  Serial.println(F(" seconds"));
  
  // Turn off LED
  led.setBlink(BLINK_OFF);
  led.update();
  
  // Flush serial output
  Serial.flush();
  
  // Configure ESP32 to wake up after the specified time
  esp_sleep_enable_timer_wakeup(DEEP_SLEEP_DURATION);
  
  Serial.println(F("Going to sleep now..."));
  Serial.flush();
  
  // Enter deep sleep
  esp_deep_sleep_start();
  
  // This line will never be reached
#endif
}
#endif
#endif
