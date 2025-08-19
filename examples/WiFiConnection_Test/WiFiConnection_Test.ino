/*
  WiFiConnection_Test.ino - WiFiConnection class test sketch
  
  This sketch demonstrates the usage of the WiFiConnection class
  for ESP32 WiFi connectivity and HTTP communication.
  
  Features tested:
  - WiFi connection with default and custom credentials
  - HTTP GET requests
  - HTTP POST requests
  - Connection status monitoring
  - Auto-reconnection functionality
  - Serial command interface for manual testing
  
  Serial Commands:
  - 'c' - Connect to WiFi
  - 'd' - Disconnect from WiFi
  - 's' - Show status
  - 'g' - HTTP GET test
  - 'p' - HTTP POST test
  - 'r' - Toggle auto-reconnect
  - 'h' - Show help
  
  Created for Water Wars project
*/

#include "WiFiConnection.h"
#include "OnboardLED.h"

// Create WiFi connection instance
WiFiConnection wifi;

// Create LED instance for status indication
OnboardLED led;

// Test URLs
// const char* TEST_GET_URL = "http://httpbin.org/get";
// const char* TEST_POST_URL = "http://httpbin.org/post";
const char* TEST_GET_URL = "http://192.168.1.4:3000/";
const char* TEST_POST_URL = "http://192.168.1.4:3000/api/water-data";

// Timing variables
unsigned long lastStatusCheck = 0;
const unsigned long STATUS_CHECK_INTERVAL = 5000; // 5 seconds

// Test variables
int testCounter = 0;

void setup() {
  Serial.begin(115200);
  while (!Serial) {
    delay(10);
  }
  
  Serial.println(F("WiFiConnection Class Test"));
  Serial.println(F("========================"));
  
  // Initialize LED for status indication
  if (!led.begin()) {
    Serial.println(F("LED initialization failed!"));
  } else {
    // Start with slow blink to indicate system starting
    led.setBlink(BLINK_SLOW);
  }
  
  // Initialize WiFi connection
  if (!wifi.begin()) {
    Serial.println(F("WiFi initialization failed!"));
    led.setBlink(BLINK_FAST); // Error indication
    while (true) {
      led.update();
      delay(1000);
    }
  }
  
  Serial.println(F("WiFi initialized successfully"));
  Serial.println();
  
  // Attempt to connect with default credentials
  Serial.println(F("Connecting to default WiFi network..."));
  led.setBlink(BLINK_NORMAL); // Connecting indication
  
  if (wifi.connect()) {
    Serial.println(F("Connected successfully!"));
    led.setBlink(BLINK_HEARTBEAT); // Connected indication
    
    // Perform initial HTTP tests
    delay(2000);
    performHttpTests();
  } else {
    Serial.println(F("Initial connection failed"));
    led.setBlink(BLINK_SOS); // Connection failed indication
  }
  
  printHelp();
}

void loop() {
  // Update WiFi connection (handles auto-reconnection)
  wifi.update();
  
  // Update LED status
  led.update();
  
  // Update LED based on WiFi status
  updateLEDStatus();
  
  // Periodic status check
  if (millis() - lastStatusCheck > STATUS_CHECK_INTERVAL) {
    lastStatusCheck = millis();
    
    if (wifi.isConnected()) {
      Serial.print(F("[Status] Connected - IP: "));
      Serial.print(wifi.getIPAddress());
      Serial.print(F(", RSSI: "));
      Serial.print(wifi.getRSSI());
      Serial.println(F(" dBm"));
    } else {
      Serial.println(F("[Status] Not connected"));
    }
  }
  
  // Handle serial commands
  handleSerialCommands();
  
  delay(100);
}

void updateLEDStatus() {
  static WiFiStatus lastStatus = WIFI_DISCONNECTED;
  WiFiStatus currentStatus = wifi.getStatus();
  
  if (currentStatus != lastStatus) {
    switch (currentStatus) {
      case WIFI_DISCONNECTED:
        led.setBlink(BLINK_OFF);
        break;
      case WIFI_CONNECTING:
        led.setBlink(BLINK_NORMAL);
        break;
      case WIFI_CONNECTED:
        led.setBlink(BLINK_HEARTBEAT);
        break;
      case WIFI_CONNECTION_FAILED:
        led.setBlink(BLINK_SOS);
        break;
      case WIFI_CONNECTION_LOST:
        led.flashTimes(5, 200); // Flash 5 times when connection lost
        break;
    }
    lastStatus = currentStatus;
  }
}

void handleSerialCommands() {
  if (Serial.available()) {
    char command = Serial.read();
    Serial.read(); // consume newline
    
    switch (command) {
      case 'c':
        connectToWiFi();
        break;
      case 'd':
        disconnectFromWiFi();
        break;
      case 's':
        showStatus();
        break;
      case 'g':
        performHttpGet();
        break;
      case 'p':
        performHttpPost();
        break;
      case 'r':
        toggleAutoReconnect();
        break;
      case 'h':
        printHelp();
        break;
      default:
        Serial.println(F("Unknown command. Type 'h' for help."));
        break;
    }
  }
}

void connectToWiFi() {
  Serial.println(F("\nConnecting to WiFi..."));
  led.setBlink(BLINK_NORMAL);
  
  if (wifi.connect()) {
    Serial.println(F("Connection successful!"));
    led.setBlink(BLINK_HEARTBEAT);
  } else {
    Serial.println(F("Connection failed!"));
    led.setBlink(BLINK_SOS);
  }
}

void disconnectFromWiFi() {
  Serial.println(F("\nDisconnecting from WiFi..."));
  wifi.disconnect();
  led.setBlink(BLINK_OFF);
  Serial.println(F("Disconnected."));
}

void showStatus() {
  Serial.println();
  wifi.printStatus();
}

void performHttpGet() {
  if (!wifi.isConnected()) {
    Serial.println(F("\nHTTP GET failed: Not connected to WiFi"));
    return;
  }
  
  Serial.println(F("\nPerforming HTTP GET test..."));
  led.setBlink(BLINK_FAST); // Indicate network activity
  
  HTTPResponse response = wifi.httpGet(TEST_GET_URL);
  
  Serial.print(F("Status Code: "));
  Serial.println(response.statusCode);
  Serial.print(F("Success: "));
  Serial.println(response.success ? "YES" : "NO");
  Serial.print(F("Response Length: "));
  Serial.println(response.body.length());
  
  if (response.success && response.body.length() < 500) {
    Serial.println(F("Response Body:"));
    Serial.println(response.body);
  }
  
  led.setBlink(BLINK_HEARTBEAT); // Back to connected status
}

void performHttpPost() {
  if (!wifi.isConnected()) {
    Serial.println(F("\nHTTP POST failed: Not connected to WiFi"));
    return;
  }
  
  Serial.println(F("\nPerforming HTTP POST test..."));
  led.setBlink(BLINK_FAST); // Indicate network activity
  
  testCounter++;
  // String postBody = "{\"test\": \"WaterWars WiFi Test\", \"counter\": " + String(testCounter) + ", \"device\": \"ESP32\"}";
  String postBody = "{\"sensor_id\":\"PoC001\",\"water_level\":" + String(testCounter) + ",\"temperature\":36.6,\"status\":\"OK\"}";

  HTTPResponse response = wifi.httpPost(TEST_POST_URL, postBody.c_str());
  
  Serial.print(F("Status Code: "));
  Serial.println(response.statusCode);
  Serial.print(F("Success: "));
  Serial.println(response.success ? "YES" : "NO");
  Serial.print(F("Response Length: "));
  Serial.println(response.body.length());
  
  if (response.success && response.body.length() < 1000) {
    Serial.println(F("Response Body:"));
    Serial.println(response.body);
  }
  
  led.setBlink(BLINK_HEARTBEAT); // Back to connected status
}

void performHttpTests() {
  Serial.println(F("\n=== Performing Initial HTTP Tests ==="));
  
  delay(1000);
  performHttpGet();
  
  delay(2000);
  performHttpPost();
  
  Serial.println(F("=== Initial Tests Complete ===\n"));
}

void toggleAutoReconnect() {
  static bool autoReconnectEnabled = true;
  autoReconnectEnabled = !autoReconnectEnabled;
  wifi.setAutoReconnect(autoReconnectEnabled);
  
  Serial.print(F("\nAuto-reconnect: "));
  Serial.println(autoReconnectEnabled ? "ENABLED" : "DISABLED");
}

void printHelp() {
  Serial.println(F("\n=== WiFiConnection Test Commands ==="));
  Serial.println(F("c - Connect to WiFi"));
  Serial.println(F("d - Disconnect from WiFi"));
  Serial.println(F("s - Show status"));
  Serial.println(F("g - HTTP GET test"));
  Serial.println(F("p - HTTP POST test"));
  Serial.println(F("r - Toggle auto-reconnect"));
  Serial.println(F("h - Show this help"));
  Serial.println(F("===================================\n"));
}
