/*
  WaterWars_WiFi_LoRa.ino - Integrated WiFi and LoRa communication example
  
  This example demonstrates the combined use of LoRaComm, OnboardLED, and WiFiConnection
  classes for a complete IoT communication system. It implements:
  
  - LoRa ping-pong communication between nodes
  - WiFi connectivity for internet access
  - HTTP reporting of LoRa communication events
  - LED visual feedback for all system states
  
  The system can:
  1. Establish LoRa communication with other nodes
  2. Connect to WiFi network
  3. Report communication events to a web server
  4. Provide visual feedback through LED patterns
  
  LED Status Indicators:
  - Startup: 3 blinks (system initialization)
  - LoRa + WiFi OK: Heartbeat pattern
  - LoRa only: Normal blink
  - WiFi only: Slow blink
  - Transmitting: Fast blink
  - Error: SOS pattern
  
  Created for Water Wars project
*/

#include "LoRaComm.h"
#include "OnboardLED.h"
#include "WiFiConnection.h"

// Create instances
LoRaComm lora;
OnboardLED led;
WiFiConnection wifi;

// Configuration flags
#define INITIATING_NODE  // Comment this out for the responding node
#define ENABLE_HTTP_REPORTING  // Comment to disable HTTP reporting

// Timing variables
unsigned long lastTransmission = 0;
unsigned long lastStatusReport = 0;
const unsigned long TRANSMISSION_INTERVAL = 5000;  // 5 seconds between transmissions
const unsigned long STATUS_REPORT_INTERVAL = 30000; // 30 seconds between status reports

// Message counter
uint32_t messageCounter = 0;
uint32_t receivedMessages = 0;
uint32_t failedTransmissions = 0;

// HTTP reporting endpoint (replace with your server)
const char* REPORT_URL = "http://httpbin.org/post";

// System status
bool loraReady = false;
bool wifiReady = false;

// Function prototypes
void onDataReceived(const String& data, float rssi, float snr);
void onTransmissionComplete(bool success, int16_t state);
void sendPingMessage();
void sendPongMessage();
void reportToServer(const String& event, const String& data = "");
void updateSystemStatus();
void handleSerialCommands();

void setup() {
  // Initialize LED pin before anything else for startup indication
  pinMode(ONBOARD_LED_PIN, OUTPUT);
  digitalWrite(ONBOARD_LED_PIN, LOW);
  
  // Startup indication: 3 blinks
  for (int i = 0; i < 3; i++) {
    digitalWrite(ONBOARD_LED_PIN, HIGH);
    delay(250);
    digitalWrite(ONBOARD_LED_PIN, LOW);
    delay(250);
  }
  
  Serial.begin(115200);
  while (!Serial) {
    delay(10);
  }
  
  Serial.println(F("WaterWars Integrated Communication System"));
  Serial.println(F("======================================="));
  
  // Initialize LED
  if (!led.begin()) {
    Serial.println(F("LED initialization failed!"));
  } else {
    led.setBlink(BLINK_SLOW);
  }
  
  // Initialize WiFi
  Serial.println(F("Initializing WiFi..."));
  if (wifi.begin()) {
    Serial.println(F("Attempting WiFi connection..."));
    if (wifi.connect()) {
      wifiReady = true;
      Serial.println(F("WiFi connected successfully!"));
    } else {
      Serial.println(F("WiFi connection failed, continuing without WiFi"));
    }
  } else {
    Serial.println(F("WiFi initialization failed"));
  }
  
  // Initialize LoRa
  Serial.println(F("Initializing LoRa..."));
  if (!lora.begin(928.0, 250.0, 11, 5)) {
    Serial.println(F("LoRa initialization failed!"));
    led.setBlink(BLINK_SOS);
    while (true) {
      led.update();
      wifi.update(); // Keep WiFi alive even if LoRa fails
      delay(1000);
    }
  }
  
  loraReady = true;
  
  // Set LoRa callback functions
  lora.setDataReceivedCallback(onDataReceived);
  lora.setTransmissionCompleteCallback(onTransmissionComplete);
  
  Serial.print(F("LoRa Frequency: "));
  Serial.print(lora.getFrequency());
  Serial.println(F(" MHz"));
  
#ifdef INITIATING_NODE
  Serial.println(F("Node Mode: INITIATING"));
  delay(1000);
  sendPingMessage();
#else
  Serial.println(F("Node Mode: RESPONDING"));
  if (!lora.startReceive()) {
    Serial.println(F("Failed to start receiving mode!"));
    led.setBlink(BLINK_SOS);
  }
#endif

  updateSystemStatus();
  
  // Report system startup
  if (wifiReady) {
    reportToServer("system_startup", "{\"node_type\":\"" + String(
#ifdef INITIATING_NODE
      "initiating"
#else
      "responding"
#endif
    ) + "\",\"lora_ready\":" + String(loraReady ? "true" : "false") + "}");
  }
  
  Serial.println(F("Setup complete. System ready."));
  Serial.println(F("Commands: 's'=status, 'w'=wifi status, 'r'=report test"));
  Serial.println();
}

void loop() {
  // Update all subsystems
  led.update();
  wifi.update();
  lora.handleIncomingData();
  
  // Update system status based on connectivity
  updateSystemStatus();
  
#ifdef INITIATING_NODE
  // For initiating node, send periodic messages
  if (lora.getState() == LORA_IDLE && 
      (millis() - lastTransmission) > TRANSMISSION_INTERVAL) {
    sendPingMessage();
  }
#endif

  // Periodic status reporting
  if (wifiReady && (millis() - lastStatusReport) > STATUS_REPORT_INTERVAL) {
    lastStatusReport = millis();
    
    String statusData = "{\"messages_sent\":" + String(messageCounter) + 
                       ",\"messages_received\":" + String(receivedMessages) + 
                       ",\"failed_transmissions\":" + String(failedTransmissions) + 
                       ",\"rssi\":" + String(lora.getLastRSSI()) + 
                       ",\"snr\":" + String(lora.getLastSNR()) + 
                       ",\"wifi_rssi\":" + String(wifi.getRSSI()) + "}";
    
    reportToServer("status_report", statusData);
  }
  
  // Handle serial commands
  handleSerialCommands();
  
  delay(10);
}

void updateSystemStatus() {
  static bool lastLoraReady = false;
  static bool lastWifiReady = false;
  
  bool currentLoraReady = (lora.getState() != LORA_ERROR);
  bool currentWifiReady = wifi.isConnected();
  
  // Update status if changed
  if (currentLoraReady != lastLoraReady || currentWifiReady != lastWifiReady) {
    if (currentLoraReady && currentWifiReady) {
      led.setBlink(BLINK_HEARTBEAT); // Both systems working
    } else if (currentLoraReady && !currentWifiReady) {
      led.setBlink(BLINK_NORMAL);    // LoRa only
    } else if (!currentLoraReady && currentWifiReady) {
      led.setBlink(BLINK_SLOW);      // WiFi only
    } else {
      led.setBlink(BLINK_SOS);       // Neither working
    }
    
    lastLoraReady = currentLoraReady;
    lastWifiReady = currentWifiReady;
  }
  
  loraReady = currentLoraReady;
  wifiReady = currentWifiReady;
}

void onDataReceived(const String& data, float rssi, float snr) {
  receivedMessages++;
  
  Serial.println(F("=== DATA RECEIVED ==="));
  Serial.print(F("Message: "));
  Serial.println(data);
  Serial.print(F("RSSI: "));
  Serial.print(rssi);
  Serial.println(F(" dBm"));
  Serial.print(F("SNR: "));
  Serial.print(snr);
  Serial.println(F(" dB"));
  
  // Flash LED to indicate message received
  led.flashTimes(3, 150);
  
  // Report to server if WiFi is available
  if (wifiReady) {
    String reportData = "{\"message\":\"" + data + 
                       "\",\"rssi\":" + String(rssi) + 
                       ",\"snr\":" + String(snr) + "}";
    reportToServer("data_received", reportData);
  }
  
  // Respond based on message content
  if (data.indexOf("PING") >= 0) {
    delay(500);
    sendPongMessage();
  } else if (data.indexOf("PONG") >= 0) {
    Serial.println(F("Ping-Pong cycle completed!"));
  }
  
  Serial.println();
}

void onTransmissionComplete(bool success, int16_t state) {
  if (success) {
    Serial.println(F("=== TRANSMISSION COMPLETE ==="));
    Serial.println(F("Message sent successfully"));
    led.flashTimes(1, 100);
    
    // Report success to server
    if (wifiReady) {
      reportToServer("transmission_success", "{\"state\":" + String(state) + "}");
    }
    
#ifndef INITIATING_NODE
    // For responding node, return to listening mode
    if (!lora.startReceive()) {
      Serial.println(F("Failed to restart receiving mode!"));
    }
#endif
    
  } else {
    failedTransmissions++;
    Serial.println(F("=== TRANSMISSION FAILED ==="));
    Serial.print(F("Error code: "));
    Serial.println(state);
    led.flashTimes(5, 100);
    
    // Report failure to server
    if (wifiReady) {
      reportToServer("transmission_failed", "{\"error_code\":" + String(state) + "}");
    }
  }
  Serial.println();
}

void sendPingMessage() {
  messageCounter++;
  String message = "PING #" + String(messageCounter) + " from WaterWars Node [WiFi:" + 
                   String(wifiReady ? "ON" : "OFF") + "]";
  
  Serial.println(F("=== SENDING PING ==="));
  Serial.print(F("Message: "));
  Serial.println(message);
  
  led.setBlink(BLINK_FAST);
  
  if (lora.sendData(message)) {
    lastTransmission = millis();
    Serial.println(F("PING transmission started..."));
  } else {
    Serial.println(F("Failed to start PING transmission!"));
    failedTransmissions++;
  }
  Serial.println();
}

void sendPongMessage() {
  messageCounter++;
  String message = "PONG #" + String(messageCounter) + " from WaterWars Node [WiFi:" + 
                   String(wifiReady ? "ON" : "OFF") + "]";
  
  Serial.println(F("=== SENDING PONG ==="));
  Serial.print(F("Message: "));
  Serial.println(message);
  
  led.setBlink(BLINK_FAST);
  
  if (lora.sendData(message)) {
    Serial.println(F("PONG transmission started..."));
  } else {
    Serial.println(F("Failed to start PONG transmission!"));
    failedTransmissions++;
  }
  Serial.println();
}

void reportToServer(const String& event, const String& data) {
#ifdef ENABLE_HTTP_REPORTING
  if (!wifiReady) return;
  
  String payload = "{\"event\":\"" + event + 
                  "\",\"timestamp\":" + String(millis()) + 
                  ",\"node_id\":\"" + WiFi.macAddress() + "\"";
  
  if (data.length() > 0) {
    payload += ",\"data\":" + data;
  }
  payload += "}";
  
  Serial.print(F("[HTTP] Reporting event: "));
  Serial.println(event);
  
  HTTPResponse response = wifi.httpPost(REPORT_URL, payload.c_str());
  
  if (response.success) {
    Serial.println(F("[HTTP] Report sent successfully"));
  } else {
    Serial.print(F("[HTTP] Report failed: "));
    Serial.println(response.statusCode);
  }
#endif
}

void handleSerialCommands() {
  if (Serial.available()) {
    char command = Serial.read();
    while (Serial.available()) Serial.read(); // Clear buffer
    
    switch (command) {
      case 's':
        printSystemStatus();
        break;
      case 'w':
        wifi.printStatus();
        break;
      case 'r':
        if (wifiReady) {
          reportToServer("manual_test", "{\"test\":true}");
          Serial.println(F("Test report sent"));
        } else {
          Serial.println(F("WiFi not available for reporting"));
        }
        break;
      default:
        Serial.println(F("Commands: 's'=status, 'w'=wifi, 'r'=report test"));
        break;
    }
  }
}

void printSystemStatus() {
  Serial.println(F("\n=== SYSTEM STATUS ==="));
  Serial.print(F("LoRa: "));
  Serial.println(loraReady ? "READY" : "ERROR");
  Serial.print(F("WiFi: "));
  Serial.println(wifiReady ? "CONNECTED" : "DISCONNECTED");
  Serial.print(F("Messages Sent: "));
  Serial.println(messageCounter);
  Serial.print(F("Messages Received: "));
  Serial.println(receivedMessages);
  Serial.print(F("Failed Transmissions: "));
  Serial.println(failedTransmissions);
  
  if (loraReady) {
    Serial.print(F("Last RSSI: "));
    Serial.print(lora.getLastRSSI());
    Serial.println(F(" dBm"));
    Serial.print(F("Last SNR: "));
    Serial.print(lora.getLastSNR());
    Serial.println(F(" dB"));
  }
  
  if (wifiReady) {
    Serial.print(F("WiFi IP: "));
    Serial.println(wifi.getIPAddress());
    Serial.print(F("WiFi RSSI: "));
    Serial.print(wifi.getRSSI());
    Serial.println(F(" dBm"));
  }
  
  Serial.println(F("====================\n"));
}
