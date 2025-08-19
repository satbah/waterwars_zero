/*
  A0221AM_Test.ino - A0221AM water level sensor test sketch
  
  This sketch demonstrates the usage of the A0221AM class for
  ultrasonic water level measurement using the A0221AM sensor.
  
  Features tested:
  - Sensor initialization and connection test
  - Distance measurement
  - Water level calculation
  - Calibration functionality
  - Moving average filtering
  - Serial command interface
  
  Hardware connections:
  - UART RX -> GPIO 6 (from sensor)
  - UART TX -> GPIO 7 (to sensor)
  - ECHO pin -> GPIO 5 (pulse timing)
  - LED -> GPIO 35 (status indication)
  
  Serial Commands:
  - 'm' - Single measurement
  - 'c' - Continuous measurement mode
  - 's' - Stop continuous mode
  - 'h' - Set tank height
  - 'cal' - Calibrate sensor
  - 'reset' - Reset calibration
  - 'status' - Show sensor status
  - 'help' - Show help
  
  Created for Water Wars project
*/

#include "A0221AM.h"
#include "OnboardLED.h"

// Create sensor and LED instances
A0221AM waterSensor;
OnboardLED led;

// Test variables
bool continuousMode = false;
unsigned long lastMeasurement = 0;
const unsigned long MEASUREMENT_INTERVAL = 1000; // 1 second

// Statistics
int totalMeasurements = 0;
int successfulMeasurements = 0;
float minDistance = 99999.0;
float maxDistance = 0.0;

void setup() {
  Serial.begin(115200);
  while (!Serial) {
    delay(10);
  }
  
  Serial.println(F("A0221AM Water Level Sensor Test"));
  Serial.println(F("=============================="));
  
  // Initialize LED for status indication
  if (!led.begin()) {
    Serial.println(F("LED initialization failed!"));
  } else {
    led.setBlink(BLINK_SLOW); // Initializing
  }
  
  // Initialize water level sensor
  Serial.println(F("Initializing A0221AM sensor..."));
  
  if (!waterSensor.begin()) {
    Serial.println(F("A0221AM sensor initialization failed!"));
    led.setBlink(BLINK_SOS); // Error indication
    
    Serial.println(F("Please check:"));
    Serial.println(F("- Sensor power connection"));
    Serial.println(F("- GPIO pin connections"));
    Serial.println(F("- Sensor wiring"));
    
    while (true) {
      led.update();
      delay(1000);
    }
  }
  
  Serial.println(F("A0221AM sensor initialized successfully!"));
  led.setBlink(BLINK_HEARTBEAT); // Ready indication
  
  // Configure sensor
  waterSensor.setMaxDistance(3000.0); // 3 meters max
  waterSensor.setMinDistance(50.0);   // 5 cm min
  waterSensor.setAverageSamples(3);   // Average 3 samples
  
  // Perform initial test measurement
  Serial.println(F("\nPerforming initial test measurement..."));
  performTestMeasurement();
  
  printHelp();
}

void loop() {
  // Update LED
  led.update();
  
  // Handle continuous measurement mode
  if (continuousMode && (millis() - lastMeasurement) >= MEASUREMENT_INTERVAL) {
    performMeasurement();
    lastMeasurement = millis();
  }
  
  // Handle serial commands
  handleSerialCommands();
  
  delay(10);
}

void performTestMeasurement() {
  MeasurementResult result = waterSensor.measureDistance();
  
  Serial.print(F("Test measurement - "));
  if (result.status == MEASUREMENT_SUCCESS) {
    Serial.print(F("Distance: "));
    Serial.print(result.distance);
    Serial.print(F(" mm, Duration: "));
    Serial.print(result.duration);
    Serial.println(F(" µs"));
    led.flashTimes(2, 200); // Success indication
  } else {
    Serial.print(F("Failed - Status: "));
    Serial.println(result.status);
    led.flashTimes(5, 100); // Error indication
  }
}

void performMeasurement() {
  MeasurementResult result = waterSensor.measureDistance();
  totalMeasurements++;
  
  if (result.status == MEASUREMENT_SUCCESS) {
    successfulMeasurements++;
    
    // Update statistics
    if (result.distance < minDistance) minDistance = result.distance;
    if (result.distance > maxDistance) maxDistance = result.distance;
    
    // Display measurement
    Serial.print(F("["));
    Serial.print(millis());
    Serial.print(F("] Distance: "));
    Serial.print(result.distance, 1);
    Serial.print(F(" mm"));
    
    // Show filtered distance
    float filtered = waterSensor.getFilteredDistance();
    Serial.print(F(", Filtered: "));
    Serial.print(filtered, 1);
    Serial.print(F(" mm"));
    
    // Show water level if tank height is set
    float waterLevel = waterSensor.getWaterLevel();
    if (waterLevel >= 0) {
      Serial.print(F(", Water Level: "));
      Serial.print(waterLevel, 1);
      Serial.print(F(" mm ("));
      Serial.print(waterSensor.getWaterLevelPercentage(), 1);
      Serial.print(F("%)"));
    }
    
    Serial.println();
    
    // LED indication based on measurement
    if (waterLevel >= 0) {
      float percentage = waterSensor.getWaterLevelPercentage();
      if (percentage > 80) {
        led.setBlink(BLINK_FAST);  // High water level
      } else if (percentage > 20) {
        led.setBlink(BLINK_HEARTBEAT); // Normal level
      } else {
        led.setBlink(BLINK_SLOW);  // Low water level
      }
    } else {
      led.setBlink(BLINK_NORMAL); // No tank height set
    }
    
  } else {
    Serial.print(F("["));
    Serial.print(millis());
    Serial.print(F("] Measurement failed - Status: "));
    
    switch (result.status) {
      case MEASUREMENT_TIMEOUT:
        Serial.println(F("TIMEOUT"));
        break;
      case MEASUREMENT_OUT_OF_RANGE:
        Serial.println(F("OUT_OF_RANGE"));
        break;
      case MEASUREMENT_SENSOR_ERROR:
        Serial.println(F("SENSOR_ERROR"));
        break;
      default:
        Serial.println(F("UNKNOWN"));
        break;
    }
    
    led.flashTimes(3, 150); // Error indication
  }
}

void handleSerialCommands() {
  if (Serial.available()) {
    String command = Serial.readStringUntil('\n');
    command.trim();
    command.toLowerCase();
    
    if (command == "m") {
      singleMeasurement();
    }
    else if (command == "c") {
      startContinuousMode();
    }
    else if (command == "s") {
      stopContinuousMode();
    }
    else if (command == "h") {
      setTankHeight();
    }
    else if (command == "cal") {
      calibrateSensor();
    }
    else if (command == "reset") {
      resetCalibration();
    }
    else if (command == "status") {
      showStatus();
    }
    else if (command == "stats") {
      showStatistics();
    }
    else if (command == "help") {
      printHelp();
    }
    else {
      Serial.println(F("Unknown command. Type 'help' for available commands."));
    }
  }
}

void singleMeasurement() {
  Serial.println(F("\n=== Single Measurement ==="));
  performMeasurement();
  waterSensor.printLastMeasurement();
}

void startContinuousMode() {
  Serial.println(F("\nStarting continuous measurement mode..."));
  Serial.println(F("Type 's' to stop"));
  continuousMode = true;
  lastMeasurement = 0;
  led.setBlink(BLINK_NORMAL);
}

void stopContinuousMode() {
  if (continuousMode) {
    Serial.println(F("\nStopping continuous measurement mode"));
    continuousMode = false;
    led.setBlink(BLINK_HEARTBEAT);
  } else {
    Serial.println(F("Continuous mode is not active"));
  }
}

void setTankHeight() {
  Serial.println(F("\nEnter tank height in mm:"));
  Serial.print(F("Tank height: "));
  
  while (!Serial.available()) {
    delay(10);
  }
  
  float height = Serial.parseFloat();
  Serial.println(height);
  
  if (height > 0) {
    waterSensor.setTankHeight(height);
    Serial.print(F("Tank height set to: "));
    Serial.print(height);
    Serial.println(F(" mm"));
  } else {
    Serial.println(F("Invalid height. Please enter a positive value."));
  }
}

void calibrateSensor() {
  Serial.println(F("\nSensor Calibration"));
  Serial.println(F("Place a known object at a measured distance"));
  Serial.println(F("Enter the actual distance in mm:"));
  Serial.print(F("Actual distance: "));
  
  while (!Serial.available()) {
    delay(10);
  }
  
  float actualDistance = Serial.parseFloat();
  Serial.println(actualDistance);
  
  if (actualDistance > 0) {
    waterSensor.calibrate(actualDistance);
    Serial.println(F("Calibration complete"));
  } else {
    Serial.println(F("Invalid distance. Calibration cancelled."));
  }
}

void resetCalibration() {
  waterSensor.resetCalibration();
  Serial.println(F("Calibration reset"));
}

void showStatus() {
  Serial.println();
  waterSensor.printStatus();
}

void showStatistics() {
  Serial.println(F("\n=== Measurement Statistics ==="));
  Serial.print(F("Total Measurements: "));
  Serial.println(totalMeasurements);
  Serial.print(F("Successful: "));
  Serial.println(successfulMeasurements);
  
  if (totalMeasurements > 0) {
    float successRate = (float)successfulMeasurements / totalMeasurements * 100.0;
    Serial.print(F("Success Rate: "));
    Serial.print(successRate, 1);
    Serial.println(F("%"));
  }
  
  if (successfulMeasurements > 0) {
    Serial.print(F("Min Distance: "));
    Serial.print(minDistance, 1);
    Serial.println(F(" mm"));
    Serial.print(F("Max Distance: "));
    Serial.print(maxDistance, 1);
    Serial.println(F(" mm"));
    Serial.print(F("Range: "));
    Serial.print(maxDistance - minDistance, 1);
    Serial.println(F(" mm"));
  }
  
  Serial.println(F("============================"));
}

void printHelp() {
  Serial.println(F("\n=== A0221AM Test Commands ==="));
  Serial.println(F("m       - Single measurement"));
  Serial.println(F("c       - Start continuous measurement"));
  Serial.println(F("s       - Stop continuous measurement"));
  Serial.println(F("h       - Set tank height"));
  Serial.println(F("cal     - Calibrate sensor"));
  Serial.println(F("reset   - Reset calibration"));
  Serial.println(F("status  - Show sensor status"));
  Serial.println(F("stats   - Show measurement statistics"));
  Serial.println(F("help    - Show this help"));
  Serial.println(F("===============================\n"));
}
