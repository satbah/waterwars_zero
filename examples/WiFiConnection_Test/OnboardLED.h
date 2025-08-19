#ifndef ONBOARD_LED_H
#define ONBOARD_LED_H

#include <Arduino.h>

// ESP32のArduino Coreバージョンによる互換性対応
// v3.0以降ではLEDC関数の名前が変更されているため、バージョンチェックを行う
// もしコンパイルエラーが発生する場合は、以下のどちらかを有効にしてください：
// #define USE_OLD_LEDC_API  // 古いAPI (v2.x) を強制使用
// #define USE_NEW_LEDC_API  // 新しいAPI (v3.x) を強制使用

// オンボードLEDのGPIOピン
#define ONBOARD_LED_PIN 35

// LED点滅パターン
enum BlinkPattern {
  BLINK_OFF,           // LED消灯
  BLINK_ON,            // LED常時点灯
  BLINK_SLOW,          // ゆっくり点滅 (1秒間隔)
  BLINK_NORMAL,        // 通常点滅 (500ms間隔)
  BLINK_FAST,          // 高速点滅 (200ms間隔)
  BLINK_HEARTBEAT,     // ハートビート点滅 (短い点滅2回)
  BLINK_SOS,           // SOSパターン (... --- ...)
  BLINK_CUSTOM         // カスタムパターン
};

// LED状態
enum LEDState {
  LED_STATE_OFF,
  LED_STATE_ON,
  LED_STATE_BLINKING
};

class OnboardLED {
public:
  // コンストラクタ
  OnboardLED();
  
  // デストラクタ
  ~OnboardLED();
  
  // 初期化
  bool begin();
  
  // LED制御
  void turnOn();                              // LED点灯
  void turnOff();                             // LED消灯
  void toggle();                              // LED状態切り替え
  
  // 点滅制御
  void setBlink(BlinkPattern pattern);        // 点滅パターン設定
  void setCustomBlink(unsigned long onTime, unsigned long offTime); // カスタム点滅設定
  void stopBlink();                           // 点滅停止
  
  // 状態取得
  bool isOn();                                // LED点灯状態
  LEDState getState();                        // LED状態取得
  BlinkPattern getCurrentPattern();           // 現在の点滅パターン
  
  // メインループで呼び出す更新関数
  void update();
  
  // 一時的な点滅 (指定回数点滅後に元の状態に戻る)
  void flashTimes(int count, unsigned long duration = 100);
  
  // 明度制御 (PWM対応の場合)
  void setBrightness(uint8_t brightness);     // 0-255
  uint8_t getBrightness();
  
  // デバッグ情報
  void printStatus();

private:
  bool initialized;
  LEDState currentState;
  BlinkPattern currentPattern;
  bool ledPhysicalState;                      // 実際のLED状態 (HIGH/LOW)
  
  // 点滅タイミング制御
  unsigned long lastBlinkTime;
  unsigned long onDuration;
  unsigned long offDuration;
  bool blinkState;                            // 点滅時の内部状態
  
  // ハートビートパターン用
  int heartbeatPhase;
  unsigned long heartbeatStartTime;
  
  // SOSパターン用
  int sosPhase;
  unsigned long sosStartTime;
  const char* sosPattern = "...---...";       // SOS モールス信号
  int sosPatternIndex;
  
  // 一時点滅用
  bool isFlashing;
  int flashCount;
  int flashRemaining;
  unsigned long flashDuration;
  unsigned long flashStartTime;
  LEDState previousState;
  BlinkPattern previousPattern;
  
  // PWM制御用
  uint8_t brightness;
  bool pwmEnabled;
  
  // 内部関数
  void setPhysicalState(bool state);
  void updateBlinkPattern();
  void updateHeartbeat();
  void updateSOS();
  void updateFlash();
  unsigned long getPatternDuration(BlinkPattern pattern, bool isOnPhase);
};

#endif // ONBOARD_LED_H
