#include "LoRaComm.h"

// Static instance for interrupt handling
LoRaComm* LoRaComm::instance = nullptr;

LoRaComm::LoRaComm() 
  : radio(nullptr), 
    currentState(LORA_IDLE), 
    operationDone(false), 
    transmitFlag(false),
    transmissionState(RADIOLIB_ERR_NONE),
    dataReceivedCallback(nullptr),
    transmissionCompleteCallback(nullptr),
    lastRSSI(0.0),
    lastSNR(0.0),
    currentFrequency(928.0),
    currentSpreadingFactor(11),
    currentBandwidth(250.0) {
  
  // Set static instance for interrupt handling
  instance = this;
}

LoRaComm::~LoRaComm() {
  if (radio) {
    // RadioLib objects should be cleaned up properly
    // The warning is expected behavior for RadioLib design
    delete radio;
    radio = nullptr;
  }
  instance = nullptr;
}

bool LoRaComm::begin(float frequency, float bandwidth, uint8_t spreadingFactor, uint8_t codingRate) {
  Serial.println(F("[LoRaComm] Initializing..."));
  
  // Initialize SPI
  if (!initializeSPI()) {
    Serial.println(F("[LoRaComm] SPI initialization failed"));
    return false;
  }
  
  // Create radio instance
  radio = new SX1262(new Module(SX1262_CS, SX1262_DIO1, SX1262_RESET, SX1262_BUSY));
  
  if (!radio) {
    Serial.println(F("[LoRaComm] Failed to create radio instance"));
    return false;
  }
  
  // Configure radio
  currentFrequency = frequency;
  currentBandwidth = bandwidth;
  currentSpreadingFactor = spreadingFactor;
  
  if (!configureRadio()) {
    Serial.println(F("[LoRaComm] Radio configuration failed"));
    return false;
  }
  
  // Set interrupt handler
  radio->setDio1Action(setFlagStatic);
  
  currentState = LORA_IDLE;
  Serial.println(F("[LoRaComm] Initialization successful"));
  return true;
}

bool LoRaComm::sendData(const String& data) {
  if (!radio || currentState == LORA_TRANSMITTING) {
    Serial.println(F("[LoRaComm] Cannot send: radio not ready or already transmitting"));
    return false;
  }
  
  Serial.print(F("[LoRaComm] Sending data: "));
  Serial.println(data);
  
  // Create a non-const copy for RadioLib API
  String dataCopy = data;
  transmissionState = radio->startTransmit(dataCopy);
  if (transmissionState == RADIOLIB_ERR_NONE) {
    currentState = LORA_TRANSMITTING;
    transmitFlag = true;
    return true;
  } else {
    Serial.print(F("[LoRaComm] Send failed with code: "));
    Serial.println(transmissionState);
    currentState = LORA_ERROR;
    return false;
  }
}

bool LoRaComm::sendData(const uint8_t* data, size_t length) {
  if (!radio || currentState == LORA_TRANSMITTING) {
    Serial.println(F("[LoRaComm] Cannot send: radio not ready or already transmitting"));
    return false;
  }
  
  Serial.print(F("[LoRaComm] Sending "));
  Serial.print(length);
  Serial.println(F(" bytes"));
  
  transmissionState = radio->startTransmit(data, length);
  if (transmissionState == RADIOLIB_ERR_NONE) {
    currentState = LORA_TRANSMITTING;
    transmitFlag = true;
    return true;
  } else {
    Serial.print(F("[LoRaComm] Send failed with code: "));
    Serial.println(transmissionState);
    currentState = LORA_ERROR;
    return false;
  }
}

bool LoRaComm::startReceive() {
  if (!radio) {
    Serial.println(F("[LoRaComm] Cannot start receive: radio not initialized"));
    return false;
  }
  
  int16_t state = radio->startReceive();
  if (state == RADIOLIB_ERR_NONE) {
    currentState = LORA_RECEIVING;
    transmitFlag = false;
    Serial.println(F("[LoRaComm] Started receiving"));
    return true;
  } else {
    Serial.print(F("[LoRaComm] Start receive failed with code: "));
    Serial.println(state);
    currentState = LORA_ERROR;
    return false;
  }
}

void LoRaComm::stopReceive() {
  if (radio && currentState == LORA_RECEIVING) {
    radio->standby();
    currentState = LORA_IDLE;
    Serial.println(F("[LoRaComm] Stopped receiving"));
  }
}

bool LoRaComm::isBusy() {
  return (currentState == LORA_TRANSMITTING || currentState == LORA_RECEIVING);
}

LoRaState LoRaComm::getState() {
  return currentState;
}

void LoRaComm::setDataReceivedCallback(DataReceivedCallback callback) {
  dataReceivedCallback = callback;
}

void LoRaComm::setTransmissionCompleteCallback(TransmissionCompleteCallback callback) {
  transmissionCompleteCallback = callback;
}

void LoRaComm::handleIncomingData() {
  if (!operationDone) {
    return;
  }
  
  operationDone = false;
  
  if (transmitFlag) {
    // Transmission completed
    currentState = LORA_IDLE;
    
    if (transmissionCompleteCallback) {
      transmissionCompleteCallback(transmissionState == RADIOLIB_ERR_NONE, transmissionState);
    }
    
    if (transmissionState == RADIOLIB_ERR_NONE) {
      Serial.println(F("[LoRaComm] Transmission completed successfully"));
    } else {
      Serial.print(F("[LoRaComm] Transmission failed with code: "));
      Serial.println(transmissionState);
    }
    
    transmitFlag = false;
    
  } else {
    // Reception completed
    String receivedData;
    int16_t state = radio->readData(receivedData);
    
    if (state == RADIOLIB_ERR_NONE) {
      lastRSSI = radio->getRSSI();
      lastSNR = radio->getSNR();
      
      Serial.println(F("[LoRaComm] Data received successfully"));
      Serial.print(F("[LoRaComm] Data: "));
      Serial.println(receivedData);
      Serial.print(F("[LoRaComm] RSSI: "));
      Serial.print(lastRSSI);
      Serial.println(F(" dBm"));
      Serial.print(F("[LoRaComm] SNR: "));
      Serial.print(lastSNR);
      Serial.println(F(" dB"));
      
      if (dataReceivedCallback) {
        dataReceivedCallback(receivedData, lastRSSI, lastSNR);
      }
      
    } else {
      Serial.print(F("[LoRaComm] Reception failed with code: "));
      Serial.println(state);
    }
    
    // Continue receiving
    startReceive();
  }
}

float LoRaComm::getLastRSSI() {
  return lastRSSI;
}

float LoRaComm::getLastSNR() {
  return lastSNR;
}

float LoRaComm::getFrequency() {
  return currentFrequency;
}

bool LoRaComm::setFrequency(float frequency) {
  if (!radio) {
    return false;
  }
  
  int16_t state = radio->setFrequency(frequency);
  if (state == RADIOLIB_ERR_NONE) {
    currentFrequency = frequency;
    Serial.print(F("[LoRaComm] Frequency set to: "));
    Serial.print(frequency);
    Serial.println(F(" MHz"));
    return true;
  } else {
    Serial.print(F("[LoRaComm] Set frequency failed with code: "));
    Serial.println(state);
    return false;
  }
}

uint8_t LoRaComm::getSpreadingFactor() {
  return currentSpreadingFactor;
}

bool LoRaComm::setSpreadingFactor(uint8_t sf) {
  if (!radio || sf < 6 || sf > 12) {
    return false;
  }
  
  int16_t state = radio->setSpreadingFactor(sf);
  if (state == RADIOLIB_ERR_NONE) {
    currentSpreadingFactor = sf;
    Serial.print(F("[LoRaComm] Spreading factor set to: "));
    Serial.println(sf);
    return true;
  } else {
    Serial.print(F("[LoRaComm] Set spreading factor failed with code: "));
    Serial.println(state);
    return false;
  }
}

float LoRaComm::getBandwidth() {
  return currentBandwidth;
}

bool LoRaComm::setBandwidth(float bw) {
  if (!radio) {
    return false;
  }
  
  int16_t state = radio->setBandwidth(bw);
  if (state == RADIOLIB_ERR_NONE) {
    currentBandwidth = bw;
    Serial.print(F("[LoRaComm] Bandwidth set to: "));
    Serial.print(bw);
    Serial.println(F(" kHz"));
    return true;
  } else {
    Serial.print(F("[LoRaComm] Set bandwidth failed with code: "));
    Serial.println(state);
    return false;
  }
}

bool LoRaComm::sleep() {
  if (!radio) {
    return false;
  }
  
  int16_t state = radio->sleep();
  if (state == RADIOLIB_ERR_NONE) {
    currentState = LORA_IDLE;
    Serial.println(F("[LoRaComm] Module entered sleep mode"));
    return true;
  } else {
    Serial.print(F("[LoRaComm] Sleep failed with code: "));
    Serial.println(state);
    return false;
  }
}

bool LoRaComm::wakeup() {
  if (!radio) {
    return false;
  }
  
  int16_t state = radio->standby();
  if (state == RADIOLIB_ERR_NONE) {
    currentState = LORA_IDLE;
    Serial.println(F("[LoRaComm] Module woke up"));
    return true;
  } else {
    Serial.print(F("[LoRaComm] Wakeup failed with code: "));
    Serial.println(state);
    return false;
  }
}

void LoRaComm::setFlag() {
  operationDone = true;
}

void LoRaComm::setFlagStatic() {
  if (instance) {
    instance->setFlag();
  }
}

void LoRaComm::checkState(int16_t state) {
  if (state != RADIOLIB_ERR_NONE) {
    Serial.print(F("[LoRaComm] Configuration failed with code: "));
    Serial.println(state);
    currentState = LORA_ERROR;
  }
}

bool LoRaComm::initializeSPI() {
  Serial.println(F("[LoRaComm] Setting up SPI"));
  SPI.begin(SX1262_SCK, SX1262_MISO, SX1262_MOSI, SX1262_CS);
  SPI.setFrequency(4000000);
  Serial.printf("[LoRaComm] SPI.begin(SCK=%d, MISO=%d, MOSI=%d, CS=%d)\n", 
                SX1262_SCK, SX1262_MISO, SX1262_MOSI, SX1262_CS);
  return true;
}

bool LoRaComm::configureRadio() {
  if (!radio) {
    return false;
  }
  
  Serial.println(F("[LoRaComm] Configuring radio..."));
  
  // Initialize with basic settings (power set to maximum 22dBm)
  int16_t state = radio->begin(currentFrequency, currentBandwidth, currentSpreadingFactor, 5, 0x2B, 22, 16, 1.8, false);
  checkState(state);
  if (state != RADIOLIB_ERR_NONE) return false;
  
  // Set frequency (redundant but kept for compatibility)
  state = radio->setFrequency(currentFrequency, false);
  checkState(state);
  if (state != RADIOLIB_ERR_NONE) return false;
  
  // Set current limit
  state = radio->setCurrentLimit(140);
  checkState(state);
  if (state != RADIOLIB_ERR_NONE) return false;
  
  // Enable CRC
  state = radio->setCRC(true);
  checkState(state);
  if (state != RADIOLIB_ERR_NONE) return false;
  
  // Configure DIO2 as RF switch
  state = radio->setDio2AsRfSwitch(SX1262_DIO2_AS_RF_SWITCH);
  checkState(state);
  if (state != RADIOLIB_ERR_NONE) return false;
  
  // Set RF switch pins
  radio->setRfSwitchPins(SX1262_RXEN, SX1262_TXEN);
  
  // Enable RX boosted gain mode
  state = radio->setRxBoostedGainMode(true);
  checkState(state);
  if (state != RADIOLIB_ERR_NONE) return false;

  state = radio->setOutputPower(22);
  checkState(state);
  if (state != RADIOLIB_ERR_NONE) return false;

  Serial.println(F("[LoRaComm] Radio configuration successful"));
  return true;
}
