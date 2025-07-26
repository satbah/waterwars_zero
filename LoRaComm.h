#ifndef LORA_COMM_H
#define LORA_COMM_H

#include <Arduino.h>
#include <RadioLib.h>
#include <SPI.h>

// SX1262 pin definitions
#define SX1262_CS 8
#define SX1262_SCK 9
#define SX1262_MOSI 10
#define SX1262_MISO 11
#define SX1262_RESET 12
#define SX1262_BUSY 13
#define SX1262_DIO1 14

#define SX1262_DIO2_AS_RF_SWITCH 1
#define SX1262_TXEN RADIOLIB_NC
#define SX1262_RXEN RADIOLIB_NC

// LoRa communication states
enum LoRaState {
  LORA_IDLE,
  LORA_TRANSMITTING,
  LORA_RECEIVING,
  LORA_ERROR
};

// Callback function type for received data
typedef void (*DataReceivedCallback)(const String& data, float rssi, float snr);
typedef void (*TransmissionCompleteCallback)(bool success, int16_t state);

class LoRaComm {
public:
  // Constructor
  LoRaComm();
  
  // Destructor
  ~LoRaComm();
  
  // Initialize the LoRa module
  bool begin(float frequency = 928.0, float bandwidth = 250.0, uint8_t spreadingFactor = 11, uint8_t codingRate = 5);
  
  // Send data
  bool sendData(const String& data);
  bool sendData(const uint8_t* data, size_t length);
  
  // Start receiving mode
  bool startReceive();
  
  // Stop receiving mode
  void stopReceive();
  
  // Check if module is busy
  bool isBusy();
  
  // Get current state
  LoRaState getState();
  
  // Set callbacks
  void setDataReceivedCallback(DataReceivedCallback callback);
  void setTransmissionCompleteCallback(TransmissionCompleteCallback callback);
  
  // Handle incoming data (call in loop)
  void handleIncomingData();
  
  // Get last RSSI
  float getLastRSSI();
  
  // Get last SNR
  float getLastSNR();
  
  // Get frequency
  float getFrequency();
  
  // Set frequency
  bool setFrequency(float frequency);
  
  // Get spreading factor
  uint8_t getSpreadingFactor();
  
  // Set spreading factor
  bool setSpreadingFactor(uint8_t sf);
  
  // Get bandwidth
  float getBandwidth();
  
  // Set bandwidth
  bool setBandwidth(float bw);
  
  // Sleep mode
  bool sleep();
  
  // Wake up from sleep
  bool wakeup();

private:
  SX1262* radio;
  LoRaState currentState;
  bool operationDone;
  bool transmitFlag;
  int16_t transmissionState;
  
  DataReceivedCallback dataReceivedCallback;
  TransmissionCompleteCallback transmissionCompleteCallback;
  
  float lastRSSI;
  float lastSNR;
  float currentFrequency;
  uint8_t currentSpreadingFactor;
  float currentBandwidth;
  
  // Internal functions
  void setFlag();
  static void setFlagStatic();
  void checkState(int16_t state);
  bool initializeSPI();
  bool configureRadio();
  
  // Static instance for interrupt handling
  static LoRaComm* instance;
};

#endif // LORA_COMM_H
