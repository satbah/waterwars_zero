/*
  A0221AM.h - A0221AM ultrasonic water level sensor class
  
  This class provides a simple interface for the A0221AM ultrasonic water level sensor.
  The sensor measures distance to water surface using ultrasonic waves.
  
  Features:
  - Ultrasonic distance measurement
  - Water level calculation
  - Configurable sensor parameters
  - Error detection and filtering
  - Calibration support
  
  Hardware connections:
  - UART TX -> GPIO 7 (to sensor)
  - UART RX -> GPIO 6 (from sensor)
  - ECHO pin -> GPIO 5 (pulse timing)
  
  Created for Water Wars project
*/

#ifndef A0221AM_H
#define A0221AM_H

#include <Arduino.h>
#include <HardwareSerial.h>

// Measurement status enumeration
enum MeasurementStatus {
  MEASUREMENT_SUCCESS = 0,
  MEASUREMENT_TIMEOUT = 1,
  MEASUREMENT_OUT_OF_RANGE = 2,
  MEASUREMENT_SENSOR_ERROR = 3
};

// Sensor configuration structure
struct SensorConfig {
  float maxDistance;        // Maximum measurement distance (mm)
  float minDistance;        // Minimum measurement distance (mm)
  unsigned long timeout;    // Measurement timeout (microseconds)
  int averageSamples;       // Number of samples for averaging
  float speedOfSound;       // Speed of sound (m/s)
};

// Measurement result structure
struct MeasurementResult {
  float distance;           // Distance in mm
  unsigned long duration;   // Pulse duration in microseconds
  MeasurementStatus status; // Measurement status
  unsigned long timestamp;  // Measurement timestamp
};

class A0221AM {
public:
  // Constructor
  A0221AM();
  
  // Destructor
  ~A0221AM();
  
  // Initialization
  bool begin();
  bool begin(int rxPin, int txPin, int echoPin);
  
  // Configuration
  void setConfig(const SensorConfig& config);
  SensorConfig getConfig() const;
  void setMaxDistance(float maxDistMm);
  void setMinDistance(float minDistMm);
  void setTimeout(unsigned long timeoutUs);
  void setAverageSamples(int samples);
  void setSpeedOfSound(float speedMs);
  
  // Calibration
  void calibrate(float knownDistance);
  void resetCalibration();
  
  // Measurement
  MeasurementResult measureDistance();
  float getDistance();
  float getFilteredDistance();
  bool isValidMeasurement(const MeasurementResult& result);
  
  // Water level functions
  void setTankHeight(float heightMm);
  float getWaterLevel();
  float getWaterLevelPercentage();
  
  // Status and diagnostics
  bool isConnected();
  void printStatus();
  void printLastMeasurement();
  
  // Default pin definitions
  static const int DEFAULT_RX_PIN = 6;
  static const int DEFAULT_TX_PIN = 7;
  static const int DEFAULT_ECHO_PIN = 5;
  
  // Default configuration
  static constexpr float DEFAULT_MAX_DISTANCE = 5000.0;  // 5m
  static constexpr float DEFAULT_MIN_DISTANCE = 20.0;    // 2cm
  static const unsigned long DEFAULT_TIMEOUT = 30000; // 30ms
  static const int DEFAULT_AVERAGE_SAMPLES = 3;
  
  static constexpr float DEFAULT_SPEED_OF_SOUND = 340.0; // m/s

private:
  // Hardware pins
  int rxPin;
  int txPin;
  int echoPin;
  
  // Serial communication
  HardwareSerial* sensorSerial;
  
  // Configuration
  SensorConfig config;
  
  // Calibration
  float calibrationOffset;
  bool isCalibrated;
  
  // Water level calculation
  float tankHeight;
  bool tankHeightSet;
  
  // Measurement filtering
  float lastValidDistance;
  unsigned long lastMeasurementTime;
  float movingAverage[10];
  int averageIndex;
  bool averageArrayFilled;
  
  // Last measurement result
  MeasurementResult lastResult;
  
  // Internal methods
  MeasurementResult performSingleMeasurement();
  float calculateDistance(unsigned long duration);
  void updateMovingAverage(float value);
  float getMovingAverage();
  void triggerMeasurement();
  unsigned long measurePulse();
  bool validatePins();
};

#endif // A0221AM_H
