/*
 * Battery management
 */
#include <Arduino.h>

class Battery {
public:
    static const int ADC_CTRL = 37;
    static const int VBAT_PIN = 1;
    Battery() {};
    void begin() {
        pinMode(ADC_CTRL, OUTPUT);
        pinMode(VBAT_PIN, ANALOG); // adcAttachPin(VBAT_PIN);
        analogReadResolution(10);
        // analogRead(VBAT_PIN);

        digitalWrite(ADC_CTRL, HIGH);
        uint32_t raw = 0;
        int samples = 20;
        int count = 0;
        for (int i = 0; i < samples; i++) {
            delay(10);
            int tmp = analogRead(VBAT_PIN);
            // Serial.printf("tmp=%d\n", tmp);
            if (tmp > 0) {
                raw += tmp;
                count++;
            }
        }
        digitalWrite(ADC_CTRL, LOW);

        float vbat = 5.39 * (3.3 / 1024) * raw / count;
        // Serial.print("VBAT: ");
        // Serial.println(vbat);
    };

    float readVoltage() {
        digitalWrite(ADC_CTRL, HIGH);
        uint32_t raw = 0;
        int samples = 30;
        int count = 0;
        for (int i = 0; i < samples; i++) {
            delay(5);
            int tmp = analogRead(VBAT_PIN);
            // Serial.printf("tmp=%d\n", tmp);
            if (tmp > 0) {
                raw += tmp;
                count++;
            }
        }
        digitalWrite(ADC_CTRL, LOW);

        float vbat = 5.39 * (3.3 / 1024) * raw / count;
        //Serial.printf("Battery.readVoltage: Vbat=%f\n", vbat);

        return vbat;
    }
};
