#pragma once
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

class LCD {
public:
    static const uint8_t VEXT = 36;
    static const uint8_t RST_OLED = 21;
    static const uint8_t SCL_OLED = 18;
    static const uint8_t SDA_OLED = 17;

    LCD(uint8_t address = 0x3C, int width = 128, int height = 64);
    bool begin();
    void clear();
    void print(int x, int y, const String& text, int size = 1);
    void display();
    void drawLogo(); // サンプル: ロゴや初期画面
private:
    Adafruit_SSD1306 _display;
    uint8_t i2cAddress;
    int w, h;
};
