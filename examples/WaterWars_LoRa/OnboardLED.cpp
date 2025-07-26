#include "OnboardLED.h"

OnboardLED::OnboardLED() 
  : initialized(false),
    currentState(LED_STATE_OFF),
    currentPattern(BLINK_OFF),
    ledPhysicalState(false),
    lastBlinkTime(0),
    onDuration(500),
    offDuration(500),
    blinkState(false),
    heartbeatPhase(0),
    heartbeatStartTime(0),
    sosPhase(0),
    sosStartTime(0),
    sosPatternIndex(0),
    isFlashing(false),
    flashCount(0),
    flashRemaining(0),
    flashDuration(100),
    flashStartTime(0),
    previousState(LED_STATE_OFF),
    previousPattern(BLINK_OFF),
    brightness(255),
    pwmEnabled(false) {
}

OnboardLED::~OnboardLED() {
  if (initialized) {
    turnOff();
  }
}

bool OnboardLED::begin() {
  if (initialized) {
    return true;
  }
  
  Serial.println(F("[OnboardLED] Initializing..."));
  
  // GPIOピンを出力に設定
  pinMode(ONBOARD_LED_PIN, OUTPUT);
  
  // 初期状態はOFF
  setPhysicalState(false);
  
  // PWM機能をチェック (ESP32の場合)
  #ifdef ESP32
    // ESP32ではLEDC機能を使用してPWM制御が可能
    pwmEnabled = true;
    
    // Arduino Core ESP32のバージョンによる分岐
    #ifdef USE_NEW_LEDC_API
      // 新しいAPI (v3.x) を強制使用
      ledcAttach(ONBOARD_LED_PIN, 1000, 8);
      Serial.println(F("[OnboardLED] PWM control enabled (new API)"));
    #elif defined(USE_OLD_LEDC_API)
      // 古いAPI (v2.x) を強制使用
      ledcSetup(0, 1000, 8);
      ledcAttachPin(ONBOARD_LED_PIN, 0);
      Serial.println(F("[OnboardLED] PWM control enabled (old API)"));
    #else
      // 自動判定
      #if ESP_ARDUINO_VERSION >= ESP_ARDUINO_VERSION_VAL(3, 0, 0)
        // Arduino Core ESP32 v3.x以降
        ledcAttach(ONBOARD_LED_PIN, 1000, 8);
        Serial.println(F("[OnboardLED] PWM control enabled (auto-detected new API)"));
      #else
        // Arduino Core ESP32 v2.x以前
        ledcSetup(0, 1000, 8);
        ledcAttachPin(ONBOARD_LED_PIN, 0);
        Serial.println(F("[OnboardLED] PWM control enabled (auto-detected old API)"));
      #endif
    #endif
  #else
    pwmEnabled = false;
    Serial.println(F("[OnboardLED] Digital control only"));
  #endif
  
  initialized = true;
  currentState = LED_STATE_OFF;
  currentPattern = BLINK_OFF;
  
  Serial.print(F("[OnboardLED] Initialized on GPIO "));
  Serial.println(ONBOARD_LED_PIN);
  
  return true;
}

void OnboardLED::turnOn() {
  if (!initialized) return;
  
  currentState = LED_STATE_ON;
  currentPattern = BLINK_ON;
  setPhysicalState(true);
  
  Serial.println(F("[OnboardLED] Turned ON"));
}

void OnboardLED::turnOff() {
  if (!initialized) return;
  
  currentState = LED_STATE_OFF;
  currentPattern = BLINK_OFF;
  setPhysicalState(false);
  
  Serial.println(F("[OnboardLED] Turned OFF"));
}

void OnboardLED::toggle() {
  if (!initialized) return;
  
  if (ledPhysicalState) {
    turnOff();
  } else {
    turnOn();
  }
}

void OnboardLED::setBlink(BlinkPattern pattern) {
  if (!initialized) return;
  
  currentPattern = pattern;
  lastBlinkTime = millis();
  blinkState = false;
  heartbeatPhase = 0;
  sosPhase = 0;
  sosPatternIndex = 0;
  
  switch (pattern) {
    case BLINK_OFF:
      currentState = LED_STATE_OFF;
      setPhysicalState(false);
      Serial.println(F("[OnboardLED] Blink pattern: OFF"));
      break;
      
    case BLINK_ON:
      currentState = LED_STATE_ON;
      setPhysicalState(true);
      Serial.println(F("[OnboardLED] Blink pattern: ON"));
      break;
      
    case BLINK_SLOW:
      currentState = LED_STATE_BLINKING;
      onDuration = 1000;
      offDuration = 1000;
      Serial.println(F("[OnboardLED] Blink pattern: SLOW"));
      break;
      
    case BLINK_NORMAL:
      currentState = LED_STATE_BLINKING;
      onDuration = 500;
      offDuration = 500;
      Serial.println(F("[OnboardLED] Blink pattern: NORMAL"));
      break;
      
    case BLINK_FAST:
      currentState = LED_STATE_BLINKING;
      onDuration = 200;
      offDuration = 200;
      Serial.println(F("[OnboardLED] Blink pattern: FAST"));
      break;
      
    case BLINK_HEARTBEAT:
      currentState = LED_STATE_BLINKING;
      heartbeatStartTime = millis();
      Serial.println(F("[OnboardLED] Blink pattern: HEARTBEAT"));
      break;
      
    case BLINK_SOS:
      currentState = LED_STATE_BLINKING;
      sosStartTime = millis();
      Serial.println(F("[OnboardLED] Blink pattern: SOS"));
      break;
      
    case BLINK_CUSTOM:
      currentState = LED_STATE_BLINKING;
      Serial.println(F("[OnboardLED] Blink pattern: CUSTOM"));
      break;
  }
}

void OnboardLED::setCustomBlink(unsigned long onTime, unsigned long offTime) {
  if (!initialized) return;
  
  onDuration = onTime;
  offDuration = offTime;
  setBlink(BLINK_CUSTOM);
  
  Serial.print(F("[OnboardLED] Custom blink: ON="));
  Serial.print(onTime);
  Serial.print(F("ms, OFF="));
  Serial.print(offTime);
  Serial.println(F("ms"));
}

void OnboardLED::stopBlink() {
  if (!initialized) return;
  
  setBlink(BLINK_OFF);
}

bool OnboardLED::isOn() {
  return ledPhysicalState;
}

LEDState OnboardLED::getState() {
  return currentState;
}

BlinkPattern OnboardLED::getCurrentPattern() {
  return currentPattern;
}

void OnboardLED::update() {
  if (!initialized) return;
  
  // 一時点滅の処理を最優先
  if (isFlashing) {
    updateFlash();
    return;
  }
  
  // 通常の点滅パターン処理
  switch (currentPattern) {
    case BLINK_OFF:
    case BLINK_ON:
      // 固定状態なので何もしない
      break;
      
    case BLINK_SLOW:
    case BLINK_NORMAL:
    case BLINK_FAST:
    case BLINK_CUSTOM:
      updateBlinkPattern();
      break;
      
    case BLINK_HEARTBEAT:
      updateHeartbeat();
      break;
      
    case BLINK_SOS:
      updateSOS();
      break;
  }
}

void OnboardLED::flashTimes(int count, unsigned long duration) {
  if (!initialized || count <= 0) return;
  
  // 現在の状態を保存
  previousState = currentState;
  previousPattern = currentPattern;
  
  // 一時点滅設定
  isFlashing = true;
  flashCount = count;
  flashRemaining = count * 2; // ON/OFF のペア
  flashDuration = duration;
  flashStartTime = millis();
  
  // 最初は点灯
  setPhysicalState(true);
  
  Serial.print(F("[OnboardLED] Flash "));
  Serial.print(count);
  Serial.print(F(" times, duration="));
  Serial.print(duration);
  Serial.println(F("ms"));
}

void OnboardLED::setBrightness(uint8_t bright) {
  brightness = bright;
  
  if (pwmEnabled && ledPhysicalState) {
    #ifdef ESP32
      #ifdef USE_NEW_LEDC_API
        ledcWrite(ONBOARD_LED_PIN, brightness);
      #elif defined(USE_OLD_LEDC_API)
        ledcWrite(0, brightness);
      #else
        #if ESP_ARDUINO_VERSION >= ESP_ARDUINO_VERSION_VAL(3, 0, 0)
          ledcWrite(ONBOARD_LED_PIN, brightness);
        #else
          ledcWrite(0, brightness);
        #endif
      #endif
    #endif
  }
  
  Serial.print(F("[OnboardLED] Brightness set to "));
  Serial.println(brightness);
}

uint8_t OnboardLED::getBrightness() {
  return brightness;
}

void OnboardLED::printStatus() {
  if (!initialized) {
    Serial.println(F("[OnboardLED] Not initialized"));
    return;
  }
  
  Serial.println(F("=== OnboardLED Status ==="));
  Serial.print(F("GPIO Pin: "));
  Serial.println(ONBOARD_LED_PIN);
  Serial.print(F("Physical State: "));
  Serial.println(ledPhysicalState ? "ON" : "OFF");
  Serial.print(F("LED State: "));
  
  switch (currentState) {
    case LED_STATE_OFF: Serial.println(F("OFF")); break;
    case LED_STATE_ON: Serial.println(F("ON")); break;
    case LED_STATE_BLINKING: Serial.println(F("BLINKING")); break;
  }
  
  Serial.print(F("Blink Pattern: "));
  switch (currentPattern) {
    case BLINK_OFF: Serial.println(F("OFF")); break;
    case BLINK_ON: Serial.println(F("ON")); break;
    case BLINK_SLOW: Serial.println(F("SLOW")); break;
    case BLINK_NORMAL: Serial.println(F("NORMAL")); break;
    case BLINK_FAST: Serial.println(F("FAST")); break;
    case BLINK_HEARTBEAT: Serial.println(F("HEARTBEAT")); break;
    case BLINK_SOS: Serial.println(F("SOS")); break;
    case BLINK_CUSTOM: Serial.println(F("CUSTOM")); break;
  }
  
  if (currentPattern == BLINK_CUSTOM) {
    Serial.print(F("ON Duration: "));
    Serial.print(onDuration);
    Serial.println(F("ms"));
    Serial.print(F("OFF Duration: "));
    Serial.print(offDuration);
    Serial.println(F("ms"));
  }
  
  Serial.print(F("Brightness: "));
  Serial.println(brightness);
  Serial.print(F("PWM Enabled: "));
  Serial.println(pwmEnabled ? "YES" : "NO");
  
  if (isFlashing) {
    Serial.print(F("Flashing: "));
    Serial.print(flashRemaining / 2);
    Serial.print(F(" times remaining"));
  }
  
  Serial.println(F("========================"));
}

void OnboardLED::setPhysicalState(bool state) {
  ledPhysicalState = state;
  
  if (pwmEnabled) {
    #ifdef ESP32
      #ifdef USE_NEW_LEDC_API
        if (state) {
          ledcWrite(ONBOARD_LED_PIN, brightness);
        } else {
          ledcWrite(ONBOARD_LED_PIN, 0);
        }
      #elif defined(USE_OLD_LEDC_API)
        if (state) {
          ledcWrite(0, brightness);
        } else {
          ledcWrite(0, 0);
        }
      #else
        #if ESP_ARDUINO_VERSION >= ESP_ARDUINO_VERSION_VAL(3, 0, 0)
          if (state) {
            ledcWrite(ONBOARD_LED_PIN, brightness);
          } else {
            ledcWrite(ONBOARD_LED_PIN, 0);
          }
        #else
          if (state) {
            ledcWrite(0, brightness);
          } else {
            ledcWrite(0, 0);
          }
        #endif
      #endif
    #endif
  } else {
    digitalWrite(ONBOARD_LED_PIN, state ? HIGH : LOW);
  }
}

void OnboardLED::updateBlinkPattern() {
  unsigned long currentTime = millis();
  unsigned long duration = blinkState ? onDuration : offDuration;
  
  if (currentTime - lastBlinkTime >= duration) {
    blinkState = !blinkState;
    setPhysicalState(blinkState);
    lastBlinkTime = currentTime;
  }
}

void OnboardLED::updateHeartbeat() {
  unsigned long currentTime = millis();
  unsigned long elapsed = currentTime - heartbeatStartTime;
  
  switch (heartbeatPhase) {
    case 0: // 1回目の点灯
      if (elapsed < 100) {
        setPhysicalState(true);
      } else {
        setPhysicalState(false);
        heartbeatPhase = 1;
      }
      break;
      
    case 1: // 1回目と2回目の間
      if (elapsed < 200) {
        setPhysicalState(false);
      } else {
        heartbeatPhase = 2;
      }
      break;
      
    case 2: // 2回目の点灯
      if (elapsed < 300) {
        setPhysicalState(true);
      } else {
        setPhysicalState(false);
        heartbeatPhase = 3;
      }
      break;
      
    case 3: // 長い休止
      if (elapsed >= 1500) {
        heartbeatPhase = 0;
        heartbeatStartTime = currentTime;
      }
      break;
  }
}

void OnboardLED::updateSOS() {
  unsigned long currentTime = millis();
  unsigned long elapsed = currentTime - sosStartTime;
  
  // SOSパターン: "...---..." (短短短長長長短短短)
  // 短信号: 150ms ON, 150ms OFF
  // 長信号: 450ms ON, 150ms OFF
  // 文字間: 450ms OFF
  // 単語間: 1050ms OFF
  
  const unsigned short dotDuration = 150;
  const unsigned short dashDuration = 450;
  const unsigned short symbolGap = 150;
  const unsigned short letterGap = 450;
  const unsigned short wordGap = 1050;
  
  unsigned long totalDuration = 0;
  bool shouldBeOn = false;
  
  // 各シンボルのタイミングを計算
  for (int i = 0; i < strlen(sosPattern); i++) {
    if (i == sosPatternIndex) {
      if (sosPattern[i] == '.') {
        shouldBeOn = (elapsed < totalDuration + dotDuration);
      } else if (sosPattern[i] == '-') {
        shouldBeOn = (elapsed < totalDuration + dashDuration);
      }
      break;
    }
    
    if (sosPattern[i] == '.') {
      totalDuration += dotDuration + symbolGap;
    } else if (sosPattern[i] == '-') {
      totalDuration += dashDuration + symbolGap;
    }
    
    // 文字間のギャップ
    if (i == 2 || i == 5) { // 3つのドット/ダッシュの後
      totalDuration += letterGap;
    }
  }
  
  setPhysicalState(shouldBeOn);
  
  // 次のシンボルに進む
  unsigned long nextTime = totalDuration;
  if (sosPatternIndex < strlen(sosPattern)) {
    if (sosPattern[sosPatternIndex] == '.') {
      nextTime += dotDuration + symbolGap;
    } else if (sosPattern[sosPatternIndex] == '-') {
      nextTime += dashDuration + symbolGap;
    }
    
    if (sosPatternIndex == 2 || sosPatternIndex == 5) {
      nextTime += letterGap;
    }
  }
  
  if (elapsed >= nextTime) {
    sosPatternIndex++;
    if (sosPatternIndex >= strlen(sosPattern)) {
      // パターン終了、最初から繰り返し
      sosPatternIndex = 0;
      sosStartTime = currentTime + wordGap;
    }
  }
}

void OnboardLED::updateFlash() {
  unsigned long currentTime = millis();
  
  if (currentTime - flashStartTime >= flashDuration) {
    flashRemaining--;
    flashStartTime = currentTime;
    
    // ON/OFFを交互に切り替え
    setPhysicalState(flashRemaining % 2 == 1);
    
    if (flashRemaining <= 0) {
      // 一時点滅終了、元の状態に戻る
      isFlashing = false;
      currentState = previousState;
      setBlink(previousPattern);
      
      Serial.println(F("[OnboardLED] Flash completed"));
    }
  }
}
