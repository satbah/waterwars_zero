/*
  RadioLib SX126x Ping-Pong Example

  This example is intended to run on two SX126x radios,
  and send packets between the two.

  For default module settings, see the wiki page
  https://github.com/jgromes/RadioLib/wiki/Default-configuration#sx126x---lora-modem

  For full API reference, see the GitHub Pages
  https://jgromes.github.io/RadioLib/
*/

// include the library
#include <RadioLib.h>
#include <SPI.h>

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

void checkState(int16_t state) {
  if (state != RADIOLIB_ERR_NONE) {
    Serial.print(F("[SX1262] configuration failed with code "));
    Serial.println(state);
    while (true) {}
  }
}

SX1262 radio = new Module(SX1262_CS, SX1262_DIO1, SX1262_RESET, SX1262_BUSY);

// uncomment the following only on one
// of the nodes to initiate the pings
#define INITIATING_NODE

// SX1262 has the following connections:
// NSS pin:   8
// DIO1 pin:  14
// NRST pin:  12
// BUSY pin:  13
// SX1262 radio = new Module(8, 14, 12, 13);

// or detect the pinout automatically using RadioBoards
// https://github.com/radiolib-org/RadioBoards
/*
#define RADIO_BOARD_AUTO
#include <RadioBoards.h>
Radio radio = new RadioModule();
*/

// save transmission states between loops
int transmissionState = RADIOLIB_ERR_NONE;

// flag to indicate transmission or reception state
bool transmitFlag = false;

// flag to indicate that a packet was sent or received
volatile bool operationDone = false;

// this function is called when a complete packet
// is transmitted or received by the module
// IMPORTANT: this function MUST be 'void' type
//            and MUST NOT have any arguments!
#if defined(ESP8266) || defined(ESP32)
  ICACHE_RAM_ATTR
#endif
void setFlag(void) {
  // we sent or received a packet, set the flag
  operationDone = true;
}

void setup() {
  Serial.begin(115200);

  Serial.print("[SPI] setting up SPI\n");
  SPI.begin(SX1262_SCK, SX1262_MISO, SX1262_MOSI, SX1262_CS);
  Serial.printf("SPI.begin(SCK=%d, MISO=%d, MOSI=%d, CS=%d)\n", SX1262_SCK, SX1262_MISO, SX1262_MOSI, SX1262_CS);
  SPI.setFrequency(4000000);

  // initialize SX1262 with default settings
  Serial.print(F("[SX1262] Initializing ... "));
  checkState(radio.begin(928.0, 250.0, 11, 5, 0x2B, 8, 16, 1.8, false));
  checkState(radio.setFrequency(928.0, false)); // you can remove this line and just put 869.525 instead of 868.0 in the line above once a release with the calibration range has been released.
  checkState(radio.setCurrentLimit(140));
  checkState(radio.setCRC(true));
  checkState(radio.setDio2AsRfSwitch(SX1262_DIO2_AS_RF_SWITCH));
  radio.setRfSwitchPins(SX1262_RXEN, SX1262_TXEN); // void
  checkState(radio.setRxBoostedGainMode(true));

  Serial.println(F("[SX1262] All settings succesfully changed!"));


  int state = 0;
#if 0
  int state = radio.begin();
  if (state == RADIOLIB_ERR_NONE) {
    Serial.println(F("success!"));
  } else {
    Serial.print(F("failed, code "));
    Serial.println(state);
    while (true) { delay(10); }
  }
#endif

  // set the function that will be called
  // when new packet is received

  #if defined(INITIATING_NODE)
    // send the first packet on this node
    Serial.print(F("[SX1262] Sending first packet ... "));
    transmissionState = radio.startTransmit("Hello World!");
    if (transmissionState != RADIOLIB_ERR_NONE) {
      Serial.printf("[SX1262] startTransmit() returned an error (%d)\n", transmissionState);
    }
    transmitFlag = true;
    Serial.print("[SX1262] just sent a packet.\n");
  #else
    // start listening for LoRa packets on this node
    Serial.print(F("[SX1262] Starting to listen ... "));
    state = radio.startReceive();
    if (state == RADIOLIB_ERR_NONE) {
      Serial.println(F("success!"));
    } else {
      Serial.print(F("failed, code "));
      Serial.println(state);
      while (true) { delay(10); }
    }
  #endif

  setFlag();
}

void loop() {
  //Serial.printf("operationDone = %d\n", operationDone);

  // check if the previous operation finished
  if(operationDone) {
    // reset flag
    operationDone = false;

    if(transmitFlag) {
      // the previous operation was transmission, listen for response
      // print the result
      if (transmissionState == RADIOLIB_ERR_NONE) {
        // packet was successfully sent
        Serial.println(F("transmission finished!"));

      } else {
        Serial.print(F("failed, code "));
        Serial.println(transmissionState);

      }

      // listen for response
      radio.startReceive();
      transmitFlag = false;
      setFlag();
    } else {
      // the previous operation was reception
      // print data and send another packet
      String str;
      int state = radio.readData(str);

      if (state == RADIOLIB_ERR_NONE) {
        // packet was successfully received
        Serial.println(F("[SX1262] Received packet!"));

        Serial.printf("received %d bytes\n", str.length());
        if (str.length() < 1) {
          setFlag();
          return;
        }

        // print data of the packet
        Serial.print(F("[SX1262] Data:\t\t"));
        Serial.println(str);

        // print RSSI (Received Signal Strength Indicator)
        Serial.print(F("[SX1262] RSSI:\t\t"));
        Serial.print(radio.getRSSI());
        Serial.println(F(" dBm"));

        // print SNR (Signal-to-Noise Ratio)
        Serial.print(F("[SX1262] SNR:\t\t"));
        Serial.print(radio.getSNR());
        Serial.println(F(" dB"));

      } else {
        Serial.printf("[SX1262] readData() returned an error (%d)\n", state);
      }

      // wait a second before transmitting again
      delay(1000);

      // send another one
      Serial.print(F("[SX1262] Sending another packet ... "));
      transmissionState = radio.startTransmit("Hello World!");
      transmitFlag = true;
    }
  
  }
}
