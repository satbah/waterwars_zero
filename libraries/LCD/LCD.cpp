#include "LCD.h"
#include <Wire.h>

LCD::LCD(uint8_t address, int width, int height)
    : _display(width, height, &Wire), i2cAddress(address), w(width), h(height) {}

bool LCD::begin() {
    Wire.begin(17, 18);
    if (!_display.begin(SSD1306_SWITCHCAPVCC, i2cAddress)) {
        return false;
    }
    _display.clearDisplay();
    _display.display();
    return true;
}

void LCD::clear() {
    _display.clearDisplay();
}

void LCD::print(int x, int y, const String& text, int size) {
    _display.setTextSize(size);
    _display.setTextColor(SSD1306_WHITE);
    _display.setCursor(x, y);
    _display.print(text);
}

void LCD::display() {
    _display.display();
}

void LCD::drawLogo() {
    clear();
    print(0, 0, "WaterWars", 2);
    print(0, 20, "OLED Ready!", 1);
    display();
}
