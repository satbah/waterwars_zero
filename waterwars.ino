/*
  WaterWars LoRa Communication Example
  
  This example demonstrates the use of the LoRaComm class for SX1262-based
  LoRa communication. It implements a ping-pong communication pattern
  similar to the original RadioLib example but using a cleaner class-based approach.
  
  The onboard LED (GPIO35) provides visual feedback for communication status:
  - Slow blink: Waiting for communication
  - Fast blink: Transmitting
  - Heartbeat: Receiving
  - Flash 3 times: Message received
  - Flash 5 times: Transmission failed
  
  Based on RadioLib SX126x Ping-Pong Example
  Created for Water Wars project
*/

#include "LoRaComm.h"
#include "OnboardLED.h"

// Create LoRa communication instance
LoRaComm lora;

// Create onboard LED instance
OnboardLED led;

// Configuration flags
//#define INITIATING_NODE  // Comment this out for the responding node

// Timing variables
unsigned long lastTransmission = 0;
const unsigned long TRANSMISSION_INTERVAL = 2000;  // 2 seconds between transmissions

// Message counter
uint32_t messageCounter = 0;

// Function prototypes
void onDataReceived(const String& data, float rssi, float snr);
void onTransmissionComplete(bool success, int16_t state);
void sendPingMessage();
void sendPongMessage();

void setup() {
  // Initialize LED pin before anything else for startup indication
  pinMode(ONBOARD_LED_PIN, OUTPUT);
  digitalWrite(ONBOARD_LED_PIN, LOW);  // Ensure LED is off initially
  
  // Startup indication: 3 blinks at 0.5 second intervals
  for (int i = 0; i < 3; i++) {
    digitalWrite(ONBOARD_LED_PIN, HIGH);  // Turn on LED
    delay(250);                           // On for 250ms
    digitalWrite(ONBOARD_LED_PIN, LOW);   // Turn off LED
    delay(250);                           // Off for 250ms (total 500ms interval)
  }
  
  Serial.begin(115200);
  while (!Serial) {
    delay(10);  // Wait for serial port to be ready
  }
  
  Serial.println(F("WaterWars LoRa Communication Example"));
  Serial.println(F("===================================="));
  
  // Initialize onboard LED
  if (!led.begin()) {
    Serial.println(F("LED initialization failed!"));
  } else {
    // Start with slow blink to indicate system starting
    led.setBlink(BLINK_SLOW);
  }
  
  // Initialize LoRa module
  if (!lora.begin(928.0, 250.0, 11, 5)) {
    Serial.println(F("LoRa initialization failed!"));
    // Flash LED rapidly to indicate error
    led.setBlink(BLINK_FAST);
    while (true) {
      led.update();
      delay(1000);
    }
  }
  
  // Set callback functions
  lora.setDataReceivedCallback(onDataReceived);
  lora.setTransmissionCompleteCallback(onTransmissionComplete);
  
  Serial.print(F("Frequency: "));
  Serial.print(lora.getFrequency());
  Serial.println(F(" MHz"));
  
  Serial.print(F("Bandwidth: "));
  Serial.print(lora.getBandwidth());
  Serial.println(F(" kHz"));
  
  Serial.print(F("Spreading Factor: "));
  Serial.println(lora.getSpreadingFactor());
  
#ifdef INITIATING_NODE
  Serial.println(F("Node Mode: INITIATING"));
  Serial.println(F("This node will send the first message"));
  led.setBlink(BLINK_NORMAL);  // Normal blink for initiating node
  delay(1000);  // Wait a moment before starting
  sendPingMessage();
#else
  Serial.println(F("Node Mode: RESPONDING"));
  Serial.println(F("This node will wait for incoming messages"));
  
  // Start listening for incoming messages
  if (!lora.startReceive()) {
    Serial.println(F("Failed to start receiving mode!"));
    led.setBlink(BLINK_FAST);  // Fast blink for error
    while (true) {
      led.update();
      delay(1000);
    }
  }
  led.setBlink(BLINK_HEARTBEAT);  // Heartbeat pattern for listening
#endif

  Serial.println(F("Setup complete. Starting communication..."));
  Serial.println();
}

void loop() {
  // Update LED status
  led.update();
  
  // Handle any incoming data or transmission completions
  lora.handleIncomingData();
  
#ifdef INITIATING_NODE
  // For initiating node, send periodic messages
  if (lora.getState() == LORA_IDLE && 
      (millis() - lastTransmission) > TRANSMISSION_INTERVAL) {
    sendPingMessage();
  }
#endif
  
  // Small delay to prevent excessive CPU usage
  delay(10);
}

void onDataReceived(const String& data, float rssi, float snr) {
  Serial.println(F("=== DATA RECEIVED ==="));
  Serial.print(F("Message: "));
  Serial.println(data);
  Serial.print(F("RSSI: "));
  Serial.print(rssi);
  Serial.println(F(" dBm"));
  Serial.print(F("SNR: "));
  Serial.print(snr);
  Serial.println(F(" dB"));
  Serial.println();
  
  // Flash LED 3 times to indicate message received
  led.flashTimes(3, 150);
  
  // Respond based on message content
  if (data.indexOf("PING") >= 0) {
    // Received a PING, send a PONG
    delay(500);  // Small delay before responding
    sendPongMessage();
  } else if (data.indexOf("PONG") >= 0) {
    // Received a PONG response
    Serial.println(F("Ping-Pong cycle completed!"));
    Serial.println();
  }
}

void onTransmissionComplete(bool success, int16_t state) {
  if (success) {
    Serial.println(F("=== TRANSMISSION COMPLETE ==="));
    Serial.println(F("Message sent successfully"));
    
    // Flash LED once to indicate successful transmission
    led.flashTimes(1, 100);
    
#ifndef INITIATING_NODE
    // For responding node, return to listening mode after sending
    if (!lora.startReceive()) {
      Serial.println(F("Failed to restart receiving mode!"));
      led.setBlink(BLINK_FAST);  // Error indication
    } else {
      led.setBlink(BLINK_HEARTBEAT);  // Back to listening mode
    }
#else
    // For initiating node, return to normal blink pattern
    led.setBlink(BLINK_NORMAL);
#endif
    
  } else {
    Serial.println(F("=== TRANSMISSION FAILED ==="));
    Serial.print(F("Error code: "));
    Serial.println(state);
    
    // Flash LED 5 times to indicate transmission failure
    led.flashTimes(5, 100);
  }
  Serial.println();
}

void sendPingMessage() {
  messageCounter++;
  String message = "PING #" + String(messageCounter) + " from WaterWars Node";
  
  Serial.println(F("=== SENDING PING ==="));
  Serial.print(F("Message: "));
  Serial.println(message);
  
  // Set LED to fast blink during transmission
  led.setBlink(BLINK_FAST);
  
  if (lora.sendData(message)) {
    lastTransmission = millis();
    Serial.println(F("PING transmission started..."));
  } else {
    Serial.println(F("Failed to start PING transmission!"));
    led.flashTimes(5, 100);  // Error indication
  }
  Serial.println();
}

void sendPongMessage() {
  messageCounter++;
  String message = "PONG #" + String(messageCounter) + " from WaterWars Node";
  
  Serial.println(F("=== SENDING PONG ==="));
  Serial.print(F("Message: "));
  Serial.println(message);
  
  // Set LED to fast blink during transmission
  led.setBlink(BLINK_FAST);
  
  if (lora.sendData(message)) {
    Serial.println(F("PONG transmission started..."));
  } else {
    Serial.println(F("Failed to start PONG transmission!"));
    led.flashTimes(5, 100);  // Error indication
  }
  Serial.println();
}
