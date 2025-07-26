/*
  OnboardLED Test Example
  
  This example demonstrates all the features of the OnboardLED class
  for controlling the onboard LED connected to GPIO35.
  
  Features tested:
  - Basic ON/OFF control
  - Various blink patterns (SLOW, NORMAL, FAST, HEARTBEAT, SOS)
  - Custom blink patterns
  - Flash functionality
  - PWM brightness control (ESP32 only)
  - Status reporting
  
  Created for Water Wars project
*/

#include "OnboardLED.h"

// Create onboard LED instance
OnboardLED led;

// Test sequence variables
unsigned long lastTest = 0;
int testPhase = 0;
const unsigned long TEST_INTERVAL = 5000;  // 5 seconds per test

// Function prototypes
void runTestSequence();
void printTestInfo(const char* testName);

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
  
  Serial.println(F("OnboardLED Test Example"));
  Serial.println(F("======================="));
  
  // Initialize LED
  if (!led.begin()) {
    Serial.println(F("LED initialization failed!"));
    while (true) {
      delay(1000);
    }
  }
  
  Serial.println(F("LED initialized successfully"));
  Serial.println(F("Starting test sequence..."));
  Serial.println();
  
  // Print initial status
  led.printStatus();
  Serial.println();
  
  lastTest = millis();
}

void loop() {
  // Update LED
  led.update();
  
  // Run test sequence
  if (millis() - lastTest >= TEST_INTERVAL) {
    runTestSequence();
    lastTest = millis();
  }
  
  // Check for serial commands
  if (Serial.available()) {
    char command = Serial.read();
    
    switch (command) {
      case '0':
        printTestInfo("Manual: LED OFF");
        led.turnOff();
        break;
        
      case '1':
        printTestInfo("Manual: LED ON");
        led.turnOn();
        break;
        
      case 't':
        printTestInfo("Manual: Toggle LED");
        led.toggle();
        break;
        
      case 's':
        printTestInfo("Manual: Slow Blink");
        led.setBlink(BLINK_SLOW);
        break;
        
      case 'n':
        printTestInfo("Manual: Normal Blink");
        led.setBlink(BLINK_NORMAL);
        break;
        
      case 'f':
        printTestInfo("Manual: Fast Blink");
        led.setBlink(BLINK_FAST);
        break;
        
      case 'h':
        printTestInfo("Manual: Heartbeat");
        led.setBlink(BLINK_HEARTBEAT);
        break;
        
      case 'o':
        printTestInfo("Manual: SOS Pattern");
        led.setBlink(BLINK_SOS);
        break;
        
      case 'c':
        printTestInfo("Manual: Custom Blink (100ms ON, 300ms OFF)");
        led.setCustomBlink(100, 300);
        break;
        
      case 'F':
        printTestInfo("Manual: Flash 5 times");
        led.flashTimes(5, 200);
        break;
        
      case 'b':
        printTestInfo("Manual: Set brightness to 50%");
        led.setBrightness(128);
        break;
        
      case 'B':
        printTestInfo("Manual: Set brightness to 100%");
        led.setBrightness(255);
        break;
        
      case 'p':
        Serial.println(F("=== Current Status ==="));
        led.printStatus();
        break;
        
      case 'r':
        Serial.println(F("Restarting automatic test sequence..."));
        testPhase = 0;
        lastTest = millis();
        break;
        
      default:
        Serial.println(F("Unknown command. Available commands:"));
        Serial.println(F("0 - LED OFF"));
        Serial.println(F("1 - LED ON"));
        Serial.println(F("t - Toggle"));
        Serial.println(F("s - Slow blink"));
        Serial.println(F("n - Normal blink"));
        Serial.println(F("f - Fast blink"));
        Serial.println(F("h - Heartbeat"));
        Serial.println(F("o - SOS"));
        Serial.println(F("c - Custom blink"));
        Serial.println(F("F - Flash 5 times"));
        Serial.println(F("b - Brightness 50%"));
        Serial.println(F("B - Brightness 100%"));
        Serial.println(F("p - Print status"));
        Serial.println(F("r - Restart test sequence"));
        break;
    }
    
    // Clear remaining characters
    while (Serial.available()) {
      Serial.read();
    }
    Serial.println();
  }
  
  delay(10);
}

void runTestSequence() {
  switch (testPhase) {
    case 0:
      printTestInfo("LED OFF");
      led.turnOff();
      break;
      
    case 1:
      printTestInfo("LED ON");
      led.turnOn();
      break;
      
    case 2:
      printTestInfo("Slow Blink (1 second interval)");
      led.setBlink(BLINK_SLOW);
      break;
      
    case 3:
      printTestInfo("Normal Blink (500ms interval)");
      led.setBlink(BLINK_NORMAL);
      break;
      
    case 4:
      printTestInfo("Fast Blink (200ms interval)");
      led.setBlink(BLINK_FAST);
      break;
      
    case 5:
      printTestInfo("Heartbeat Pattern");
      led.setBlink(BLINK_HEARTBEAT);
      break;
      
    case 6:
      printTestInfo("SOS Pattern (... --- ...)");
      led.setBlink(BLINK_SOS);
      break;
      
    case 7:
      printTestInfo("Custom Blink (150ms ON, 1000ms OFF)");
      led.setCustomBlink(150, 1000);
      break;
      
    case 8:
      printTestInfo("Flash Test (3 times, 200ms each)");
      led.flashTimes(3, 200);
      delay(2000);  // Wait for flash to complete
      break;
      
    case 9:
      printTestInfo("Brightness Test (50%)");
      led.setBrightness(128);
      led.turnOn();
      break;
      
    case 10:
      printTestInfo("Brightness Test (25%)");
      led.setBrightness(64);
      led.turnOn();
      break;
      
    case 11:
      printTestInfo("Brightness Test (100%)");
      led.setBrightness(255);
      led.turnOn();
      break;
      
    case 12:
      printTestInfo("Final Status Report");
      led.printStatus();
      break;
      
    default:
      // Reset test sequence
      testPhase = -1;
      Serial.println(F("Test sequence complete. Restarting..."));
      Serial.println();
      break;
  }
  
  testPhase++;
}

void printTestInfo(const char* testName) {
  Serial.print(F("=== Test Phase "));
  Serial.print(testPhase);
  Serial.print(F(": "));
  Serial.print(testName);
  Serial.println(F(" ==="));
}
