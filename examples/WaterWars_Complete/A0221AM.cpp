/*
  A0221AM.cpp - A0221AM ultrasonic water level sensor class implementation
  
  Created for Water Wars project
*/

#include "A0221AM.h"

A0221AM::A0221AM() {
  rxPin = DEFAULT_RX_PIN;
  txPin = DEFAULT_TX_PIN;
  echoPin = DEFAULT_ECHO_PIN;
  sensorSerial = &Serial1;
  
  // Initialize configuration with defaults
  config.maxDistance = DEFAULT_MAX_DISTANCE;
  config.minDistance = DEFAULT_MIN_DISTANCE;
  config.timeout = DEFAULT_TIMEOUT;
  config.averageSamples = DEFAULT_AVERAGE_SAMPLES;
  config.speedOfSound = DEFAULT_SPEED_OF_SOUND;
  
  // Initialize calibration
  calibrationOffset = 0.0;
  isCalibrated = false;
  
  // Initialize water level calculation
  tankHeight = 0.0;
  tankHeightSet = false;
  
  // Initialize filtering
  lastValidDistance = 0.0;
  lastMeasurementTime = 0;
  averageIndex = 0;
  averageArrayFilled = false;
  
  // Initialize moving average array
  for (int i = 0; i < 10; i++) {
    movingAverage[i] = 0.0;
  }
  
  // Initialize last result
  lastResult.distance = 0.0;
  lastResult.duration = 0;
  lastResult.status = MEASUREMENT_SENSOR_ERROR;
  lastResult.timestamp = 0;
}

A0221AM::~A0221AM() {
  // Cleanup if needed
}

bool A0221AM::begin() {
  return begin(DEFAULT_RX_PIN, DEFAULT_TX_PIN, DEFAULT_ECHO_PIN);
}

bool A0221AM::begin(int rxPin, int txPin, int echoPin) {
  this->rxPin = rxPin;
  this->txPin = txPin;
  this->echoPin = echoPin;
  
  Serial.println(F("[AM0221] Initializing water level sensor..."));
  
  if (!validatePins()) {
    Serial.println(F("[AM0221] Invalid pin configuration"));
    return false;
  }
  
  // Configure ECHO pin as input
  pinMode(echoPin, INPUT);
  
  // Initialize UART communication
  sensorSerial->begin(9600, SERIAL_8N1, rxPin, txPin);
  
  if (!(*sensorSerial)) {
    Serial.println(F("[AM0221] Failed to initialize sensor UART"));
    return false;
  }
  
  Serial.println(F("[AM0221] Sensor UART initialized successfully"));
  
  // Wait for sensor stabilization
  delay(100);
  
  // Send initial trigger to check sensor response
  triggerMeasurement();
  delay(500);
  
  // Perform test measurement
  MeasurementResult testResult = performSingleMeasurement();
  if (testResult.status == MEASUREMENT_SUCCESS) {
    Serial.println(F("[AM0221] Sensor initialized successfully"));
    Serial.print(F("[AM0221] Test measurement: "));
    Serial.print(testResult.distance);
    Serial.println(F(" mm"));
    return true;
  } else {
    Serial.println(F("[AM0221] Sensor test measurement failed"));
    return false;
  }
}

void A0221AM::setConfig(const SensorConfig& config) {
  this->config = config;
  Serial.println(F("[AM0221] Configuration updated"));
}

SensorConfig A0221AM::getConfig() const {
  return config;
}

void A0221AM::setMaxDistance(float maxDistMm) {
  config.maxDistance = maxDistMm;
  Serial.print(F("[AM0221] Max distance set to: "));
  Serial.print(maxDistMm);
  Serial.println(F(" mm"));
}

void A0221AM::setMinDistance(float minDistMm) {
  config.minDistance = minDistMm;
  Serial.print(F("[AM0221] Min distance set to: "));
  Serial.print(minDistMm);
  Serial.println(F(" mm"));
}

void A0221AM::setTimeout(unsigned long timeoutUs) {
  config.timeout = timeoutUs;
  Serial.print(F("[AM0221] Timeout set to: "));
  Serial.print(timeoutUs);
  Serial.println(F(" microseconds"));
}

void A0221AM::setAverageSamples(int samples) {
  config.averageSamples = constrain(samples, 1, 10);
  Serial.print(F("[AM0221] Average samples set to: "));
  Serial.println(config.averageSamples);
}

void A0221AM::setSpeedOfSound(float speedMs) {
  config.speedOfSound = speedMs;
  Serial.print(F("[AM0221] Speed of sound set to: "));
  Serial.print(speedMs);
  Serial.println(F(" m/s"));
}

void A0221AM::calibrate(float knownDistance) {
  Serial.print(F("[AM0221] Calibrating with known distance: "));
  Serial.print(knownDistance);
  Serial.println(F(" mm"));
  
  MeasurementResult result = performSingleMeasurement();
  if (result.status == MEASUREMENT_SUCCESS) {
    calibrationOffset = knownDistance - result.distance;
    isCalibrated = true;
    Serial.print(F("[AM0221] Calibration offset: "));
    Serial.print(calibrationOffset);
    Serial.println(F(" mm"));
  } else {
    Serial.println(F("[AM0221] Calibration failed - measurement error"));
  }
}

void A0221AM::resetCalibration() {
  calibrationOffset = 0.0;
  isCalibrated = false;
  Serial.println(F("[AM0221] Calibration reset"));
}

MeasurementResult A0221AM::measureDistance() {
  // Take multiple samples for averaging
  float totalDistance = 0.0;
  int validSamples = 0;
  
  for (int i = 0; i < config.averageSamples; i++) {
    MeasurementResult result = performSingleMeasurement();
    
    if (result.status == MEASUREMENT_SUCCESS) {
      totalDistance += result.distance;
      validSamples++;
      lastResult = result; // Keep last successful measurement
    }
    
    if (i < config.averageSamples - 1) {
      delay(50); // Short delay between measurements
    }
  }
  
  if (validSamples > 0) {
    lastResult.distance = totalDistance / validSamples;
    
    // Apply calibration offset
    if (isCalibrated) {
      lastResult.distance += calibrationOffset;
    }
    
    // Update moving average
    updateMovingAverage(lastResult.distance);
    
    lastResult.status = MEASUREMENT_SUCCESS;
    lastResult.timestamp = millis();
    lastValidDistance = lastResult.distance;
    lastMeasurementTime = lastResult.timestamp;
  } else {
    lastResult.status = MEASUREMENT_SENSOR_ERROR;
  }
  
  return lastResult;
}

float A0221AM::getDistance() {
  MeasurementResult result = measureDistance();
  if (result.status == MEASUREMENT_SUCCESS) {
    return result.distance;
  }
  return -1.0; // Error value
}

float A0221AM::getFilteredDistance() {
  measureDistance(); // Update measurement
  return getMovingAverage();
}

bool A0221AM::isValidMeasurement(const MeasurementResult& result) {
  return (result.status == MEASUREMENT_SUCCESS &&
          result.distance >= config.minDistance &&
          result.distance <= config.maxDistance);
}

void A0221AM::setTankHeight(float heightMm) {
  tankHeight = heightMm;
  tankHeightSet = true;
  Serial.print(F("[AM0221] Tank height set to: "));
  Serial.print(heightMm);
  Serial.println(F(" mm"));
}

float A0221AM::getWaterLevel() {
  if (!tankHeightSet) {
    Serial.println(F("[AM0221] Tank height not set"));
    return -1.0;
  }
  
  float distance = getFilteredDistance();
  if (distance < 0) {
    return -1.0; // Measurement error
  }
  
  // Water level = tank height - distance to water surface
  float waterLevel = tankHeight - distance;
  return max(0.0f, waterLevel); // Ensure non-negative
}

float A0221AM::getWaterLevelPercentage() {
  if (!tankHeightSet) {
    return -1.0;
  }
  
  float waterLevel = getWaterLevel();
  if (waterLevel < 0) {
    return -1.0;
  }
  
  return (waterLevel / tankHeight) * 100.0;
}

bool A0221AM::isConnected() {
  MeasurementResult result = performSingleMeasurement();
  return (result.status == MEASUREMENT_SUCCESS);
}

void A0221AM::printStatus() {
  Serial.println(F("=== AM0221 Water Level Sensor Status ==="));
  Serial.print(F("RX Pin: "));
  Serial.println(rxPin);
  Serial.print(F("TX Pin: "));
  Serial.println(txPin);
  Serial.print(F("Echo Pin: "));
  Serial.println(echoPin);
  
  Serial.print(F("Max Distance: "));
  Serial.print(config.maxDistance);
  Serial.println(F(" mm"));
  Serial.print(F("Min Distance: "));
  Serial.print(config.minDistance);
  Serial.println(F(" mm"));
  Serial.print(F("Timeout: "));
  Serial.print(config.timeout);
  Serial.println(F(" µs"));
  Serial.print(F("Average Samples: "));
  Serial.println(config.averageSamples);
  Serial.print(F("Speed of Sound: "));
  Serial.print(config.speedOfSound);
  Serial.println(F(" m/s"));
  
  Serial.print(F("Calibrated: "));
  Serial.println(isCalibrated ? "YES" : "NO");
  if (isCalibrated) {
    Serial.print(F("Calibration Offset: "));
    Serial.print(calibrationOffset);
    Serial.println(F(" mm"));
  }
  
  Serial.print(F("Tank Height Set: "));
  Serial.println(tankHeightSet ? "YES" : "NO");
  if (tankHeightSet) {
    Serial.print(F("Tank Height: "));
    Serial.print(tankHeight);
    Serial.println(F(" mm"));
  }
  
  Serial.print(F("Sensor Connected: "));
  Serial.println(isConnected() ? "YES" : "NO");
  
  Serial.println(F("======================================"));
}

void A0221AM::printLastMeasurement() {
  Serial.println(F("=== Last Measurement ==="));
  Serial.print(F("Distance: "));
  Serial.print(lastResult.distance);
  Serial.println(F(" mm"));
  Serial.print(F("Duration: "));
  Serial.print(lastResult.duration);
  Serial.println(F(" µs"));
  Serial.print(F("Status: "));
  
  switch (lastResult.status) {
    case MEASUREMENT_SUCCESS:
      Serial.println(F("SUCCESS"));
      break;
    case MEASUREMENT_TIMEOUT:
      Serial.println(F("TIMEOUT"));
      break;
    case MEASUREMENT_OUT_OF_RANGE:
      Serial.println(F("OUT_OF_RANGE"));
      break;
    case MEASUREMENT_SENSOR_ERROR:
      Serial.println(F("SENSOR_ERROR"));
      break;
  }
  
  Serial.print(F("Timestamp: "));
  Serial.println(lastResult.timestamp);
  
  if (tankHeightSet) {
    float waterLevel = getWaterLevel();
    float percentage = getWaterLevelPercentage();
    Serial.print(F("Water Level: "));
    Serial.print(waterLevel);
    Serial.println(F(" mm"));
    Serial.print(F("Water Level: "));
    Serial.print(percentage);
    Serial.println(F("%"));
  }
  
  Serial.println(F("======================="));
}

MeasurementResult A0221AM::performSingleMeasurement() {
  MeasurementResult result;
  result.timestamp = millis();
  
  // Trigger measurement
  triggerMeasurement();
  
  // Measure pulse duration
  unsigned long duration = measurePulse();
  result.duration = duration;
  
  if (duration == 0) {
    result.status = MEASUREMENT_TIMEOUT;
    result.distance = 0.0;
  } else {
    // Calculate distance
    result.distance = calculateDistance(duration);
    
    // Validate range
    if (result.distance < config.minDistance || result.distance > config.maxDistance) {
      result.status = MEASUREMENT_OUT_OF_RANGE;
    } else {
      result.status = MEASUREMENT_SUCCESS;
    }
  }
  
  return result;
}

float A0221AM::calculateDistance(unsigned long duration) {
  // Distance = (duration * speed of sound) / 2
  // Convert: duration (µs) -> seconds, speed (m/s) -> mm/µs
  float distance = (float)duration * config.speedOfSound / 1000.0 / 2.0;
  return distance;
}

void A0221AM::updateMovingAverage(float value) {
  movingAverage[averageIndex] = value;
  averageIndex = (averageIndex + 1) % 10;
  
  if (averageIndex == 0) {
    averageArrayFilled = true;
  }
}

float A0221AM::getMovingAverage() {
  int count = averageArrayFilled ? 10 : averageIndex;
  if (count == 0) return lastValidDistance;
  
  float sum = 0.0;
  for (int i = 0; i < count; i++) {
    sum += movingAverage[i];
  }
  
  return sum / count;
}

void A0221AM::triggerMeasurement() {
  // Send trigger signal via UART
  sensorSerial->write(0xFF);
}

unsigned long A0221AM::measurePulse() {
  // Wait for echo pin to go HIGH
  unsigned long startTime = micros();
  while (digitalRead(echoPin) != HIGH) {
    if (micros() - startTime > config.timeout) {
      return 0; // Timeout
    }
  }
  
  // Measure HIGH pulse duration
  unsigned long pulseStart = micros();
  while (digitalRead(echoPin) == HIGH) {
    if (micros() - pulseStart > config.timeout) {
      return 0; // Timeout
    }
  }
  unsigned long pulseEnd = micros();
  
  return pulseEnd - pulseStart;
}

bool A0221AM::validatePins() {
  // Basic pin validation
  if (rxPin < 0 || txPin < 0 || echoPin < 0) {
    return false;
  }
  
  if (rxPin == txPin || rxPin == echoPin || txPin == echoPin) {
    return false;
  }
  
  return true;
}
