# WaterWars IoT System

このプロジェクトは、SX1262 LoRaモジュール、WiFi接続、超音波水位センサーを統合したIoT水位監視システムです。リアルタイムの水位監視、長距離無線通信、クラウドレポーティング機能を提供します。

## システム概要

### 主要機能
- **LoRa通信**: SX1262モジュールによる長距離無線データ伝送
- **WiFi接続**: ESP32によるインターネット接続とHTTP通信
- **水位監視**: AM0221超音波センサーによる精密な水位測定
- **LED状態表示**: システム状態と水位レベルの視覚的フィードバック
- **デュアル通信**: LoRaとWiFiによる冗長性のある通信システム
- **リアルタイム監視**: 継続的なデータ収集と分析

## ファイル構成

### コアライブラリ
- `LoRaComm.h/.cpp` - SX1262 LoRa通信クラス
- `OnboardLED.h/.cpp` - LED制御とステータス表示クラス  
- `WiFiConnection.h/.cpp` - WiFi接続・HTTP通信クラス
- `AM0221.h/.cpp` - 超音波水位センサークラス

### メインアプリケーション
- `waterwars.ino` - 基本的なLoRa ping-pong通信
- `WaterWars_LoRa.ino` - 拡張LoRa通信システム
- `WaterWars_LoRa_Advanced.ino` - 高度なLoRa通信機能

### サンプル・テスト
- `examples/OnboardLED_Test/` - LED制御テスト
- `examples/WiFiConnection_Test/` - WiFi接続テスト  
- `examples/AM0221_Test/` - 水位センサーテスト
- `examples/WaterWars_WiFi_LoRa/` - WiFi+LoRa統合システム
- `examples/WaterWars_Complete/` - 完全統合IoTシステム

## ハードウェア要件

- ESP32開発ボード
- SX1262 LoRaモジュール
- AM0221超音波水位センサー
- 接続ワイヤー

## ピン配置

```cpp
// SX1262 LoRaモジュール接続
CS    -> GPIO 8
SCK   -> GPIO 9  
MOSI  -> GPIO 10
MISO  -> GPIO 11
RESET -> GPIO 12
BUSY  -> GPIO 13
DIO1  -> GPIO 14

// AM0221水位センサー
RX    -> GPIO 6  (ESP32 TX)
TX    -> GPIO 7  (ESP32 RX) 
ECHO  -> GPIO 5

// オンボードLED
LED   -> GPIO 35
```

## Arduino IDE ファイル名の制約

### 重要な命名規則
このプロジェクトはArduino IDEで正しく動作するよう、以下の命名規則に従っています：

1. **メインスケッチファイルの命名規則**
   - フォルダ名と同じ名前の`.ino`ファイルが必要
   - 例：フォルダ名が`waterwars`の場合、`waterwars.ino`が必須

2. **ファイル名の文字制約**
   - 基本文字（A-Z、a-z）、数字（0-9）、アンダースコア（_）で開始
   - その後は基本文字、数字、アンダースコア、ドット（.）、ダッシュ（-）が使用可能
   - 最大63文字まで
   - ドット（.）で終わってはいけない
   - Windowsの予約語は使用不可

3. **複数の.inoファイルについて**
   - 同じフォルダ内の複数の`.ino`ファイルは自動的に1つのスケッチにマージされる
   - 通常は1つのメインスケッチファイルのみ使用することを推奨
   - テスト用やサンプル用の`.ino`ファイルは別フォルダに配置

4. **プロジェクト構造**
   ```
   waterwars/                      # メインスケッチフォルダ
   ├── waterwars.ino              # メインスケッチ（フォルダ名と一致）
   ├── LoRaComm.h/.cpp            # LoRa通信クラス
   ├── OnboardLED.h/.cpp          # LED制御クラス
   ├── WiFiConnection.h/.cpp      # WiFi接続・HTTP通信クラス
   ├── README.md                  # ドキュメント
   └── examples/                  # サンプルスケッチ
       ├── OnboardLED_Test/       # LEDテスト用スケッチ
       ├── WaterWars_LoRa/        # LoRa通信サンプル
       ├── WiFiConnection_Test/   # WiFi接続テストサンプル
       ├── WaterWars_WiFi_LoRa/   # WiFi+LoRa統合システム
       └── reference/             # 参考用スケッチ
   ```

### 参考資料
- [Arduino CLI Sketch Specification](https://arduino.github.io/arduino-cli/0.35/sketch-specification/)
- Arduino IDEは`.h`と`.cpp`ファイルを自動的に認識してタブに表示します

## ハードウェア要件

### SX1262 ピン接続
```
SX1262_CS     -> Pin 8   (Chip Select)
SX1262_SCK    -> Pin 9   (SPI Clock)
SX1262_MOSI   -> Pin 10  (SPI MOSI)
SX1262_MISO   -> Pin 11  (SPI MISO)
SX1262_RESET  -> Pin 12  (Reset)
SX1262_BUSY   -> Pin 13  (Busy)
SX1262_DIO1   -> Pin 14  (Interrupt)
```

### オンボードLED
```
ONBOARD_LED   -> GPIO 35 (オンボードLED)
```

### 必要なライブラリ
- RadioLib (https://github.com/jgromes/RadioLib)
- ESP32 WiFi Library (標準ライブラリ)
- ESP32 HTTPClient Library (標準ライブラリ)

## WiFiConnectionクラスの特徴

### 主な機能
- **WiFi接続管理**: SSID/パスワードによる接続、自動再接続
- **HTTP通信**: GET/POSTリクエスト、HTTPS対応
- **接続監視**: 接続状態の監視、イベント処理
- **エラー処理**: 接続失敗時の自動リトライ、詳細エラー情報
- **設定管理**: タイムアウト、ユーザーエージェント、カスタムヘッダー

### デフォルト設定
- **SSID**: "Mimas"
- **パスワード**: "08037378086"
- **接続タイムアウト**: 10秒
- **自動再接続間隔**: 5秒
- **HTTPタイムアウト**: 10秒

## LoRaCommクラスの特徴

### 主な機能
- **簡単な初期化**: `begin()` メソッドで一括設定
- **非同期通信**: コールバック関数による非同期処理
- **柔軟な設定**: 周波数、拡散率、帯域幅の動的変更
- **省電力機能**: スリープ/ウェイクアップモード
- **エラー処理**: 詳細なエラー情報とリカバリ機能
- **バイナリデータ対応**: テキストとバイナリデータの両方をサポート

## OnboardLEDクラスの特徴

### 主な機能
- **基本制御**: ON/OFF、トグル機能
- **多彩な点滅パターン**: SLOW、NORMAL、FAST、HEARTBEAT、SOS
- **カスタム点滅**: 任意のON/OFF時間設定
- **一時点滅**: 指定回数点滅後に元の状態に復帰
- **PWM制御**: ESP32での明度調整（0-255）
- **ステータス表示**: 現在の状態をシリアルで確認

### LED点滅パターンの意味（waterwars.ino）
- **起動時3回点滅**: システム起動確認（Serial初期化前）
- **ゆっくり点滅**: システム起動中
- **通常点滅**: 送信ノード待機中
- **ハートビート**: 受信ノード待機中
- **高速点滅**: 送信中またはエラー状態
- **3回点滅**: メッセージ受信
- **1回点滅**: 送信成功
- **5回点滅**: 送信失敗

### 基本的な使用方法

```cpp
#include "LoRaComm.h"
#include "OnboardLED.h"
#include "WiFiConnection.h"

LoRaComm lora;
OnboardLED led;
WiFiConnection wifi;

void setup() {
  // LED初期化
  led.begin();
  led.setBlink(BLINK_SLOW);  // 起動中表示
  
  // WiFi初期化・接続
  wifi.begin();
  if (wifi.connect()) {
    Serial.println("WiFi connected!");
  }
  
  // LoRa初期化
  if (!lora.begin(928.0, 250.0, 11, 5)) {
    led.setBlink(BLINK_FAST);  // エラー表示
    return;
  }
  
  // コールバック設定
  lora.setDataReceivedCallback(onDataReceived);
  lora.setTransmissionCompleteCallback(onTransmissionComplete);
  
  // 受信モード開始
  lora.startReceive();
  led.setBlink(BLINK_HEARTBEAT);  // 待機中表示
}

void loop() {
  // 全システム更新（必須）
  led.update();
  wifi.update();  // 自動再接続処理
  lora.handleIncomingData();
  
  // データ送信
  if (needToSend) {
    led.setBlink(BLINK_FAST);  // 送信中表示
    lora.sendData("Hello World!");
  }
  
  // HTTP通信
  if (wifi.isConnected() && needToReport) {
    HTTPResponse response = wifi.httpPost(
      "http://server.com/api/data",
      "{\"sensor_data\": 123}"
    );
    if (response.success) {
      Serial.println("Data reported successfully");
    }
  }
}

void onDataReceived(const String& data, float rssi, float snr) {
  led.flashTimes(3, 150);  // 受信通知
  Serial.println("データ受信: " + data);
  
  // HTTPでサーバーに報告
  if (wifi.isConnected()) {
    String report = "{\"message\":\"" + data + "\",\"rssi\":" + String(rssi) + "}";
    wifi.httpPost("http://server.com/api/lora", report.c_str());
  }
}

void onTransmissionComplete(bool success, int16_t state) {
  if (success) {
    led.flashTimes(1, 100);  // 送信成功
    led.setBlink(BLINK_HEARTBEAT);  // 待機モードに戻る
  } else {
    led.flashTimes(5, 100);  // 送信失敗
  }
}
```

## サンプルコードの説明

### waterwars.ino（メインスケッチ）
基本的なping-pong通信のサンプルです。オンボードLEDで通信状態を可視化します。

- **INITIATING_NODE**: この定義がある場合、最初にメッセージを送信するノードになります
- **RESPONDING_NODE**: INITIATING_NODEをコメントアウトすると、応答するノードになります

使用方法：
1. 2つのデバイスを用意
2. 1つは `#define INITIATING_NODE` を有効にして書き込み
3. もう1つは `#define INITIATING_NODE` をコメントアウトして書き込み
4. 両方を起動すると、まず3回の起動確認点滅が表示されます
5. その後、自動的にping-pong通信が始まります
6. LEDの点滅パターンで通信状態を確認できます

### examples/OnboardLED_Test/
OnboardLEDクラスの全機能をテストするサンプルです。

機能：
- **起動確認**: プログラム開始時に3回点滅でシステム起動を表示
- **自動テストシーケンス**: 5秒間隔で各機能を順次テスト
- **手動コマンド**: シリアルモニタからリアルタイム制御
- **ステータス表示**: 現在のLED状態を詳細表示

### examples/WiFiConnection_Test/
WiFiConnectionクラスの全機能をテストするサンプルです。

機能：
- **WiFi接続テスト**: デフォルト認証情報による接続
- **HTTP GET/POST**: httpbin.orgを使ったHTTPリクエストテスト
- **接続監視**: 接続状態の監視と自動再接続
- **シリアルコマンド**: リアルタイムでの接続制御とテスト

### examples/WaterWars_WiFi_LoRa/
LoRa通信とWiFi機能を統合した完全なIoTシステムのサンプルです。

機能：
- **統合通信**: LoRa ping-pong + WiFi HTTP レポート
- **状態監視**: 両システムの状態をLEDで表示
- **データレポート**: LoRa通信イベントをHTTPサーバーに報告
- **システム監視**: 定期的なステータスレポート送信

### examples/reference/
元のRadioLibサンプルコード（参考用）です。

## クラスAPIリファレンス

### 初期化・設定
- `begin(frequency, bandwidth, spreadingFactor, codingRate)` - LoRa初期化
- `setFrequency(frequency)` - 周波数設定
- `setSpreadingFactor(sf)` - 拡散率設定
- `setBandwidth(bw)` - 帯域幅設定

### 通信
- `sendData(data)` - データ送信（String）
- `sendData(data, length)` - データ送信（バイナリ）
- `startReceive()` - 受信モード開始
- `stopReceive()` - 受信モード停止

### ステータス
- `getState()` - 現在の状態取得
- `isBusy()` - 送受信中かどうか
- `getLastRSSI()` - 最後の受信RSSI
- `getLastSNR()` - 最後の受信SNR

### 省電力
- `sleep()` - スリープモード
- `wakeup()` - ウェイクアップ

### コールバック
- `setDataReceivedCallback(callback)` - データ受信コールバック設定
- `setTransmissionCompleteCallback(callback)` - 送信完了コールバック設定

### メインループ
- `handleIncomingData()` - メインループで呼び出し（必須）

## WiFiConnectionクラスAPIリファレンス

### 初期化・接続
- `begin()` - WiFi初期化
- `connect(ssid, passkey)` - 指定されたネットワークに接続
- `connect()` - デフォルト認証情報で接続
- `disconnect()` - 接続切断

### 状態管理
- `isConnected()` - 接続状態確認
- `getStatus()` - 詳細な接続状態取得
- `update()` - メインループで呼び出し（自動再接続用）
- `setAutoReconnect(enable)` - 自動再接続の有効/無効

### HTTP通信
- `httpGet(url)` - HTTP GET リクエスト
- `httpPost(url, body)` - HTTP POST リクエスト（JSON）
- `httpPost(url, body, contentType)` - HTTP POST リクエスト（カスタム）

### 設定
- `setTimeout(timeoutMs)` - HTTPタイムアウト設定
- `setUserAgent(userAgent)` - User-Agent設定
- `addHeader(name, value)` - カスタムヘッダー追加
- `clearHeaders()` - カスタムヘッダークリア

### 情報取得
- `getIPAddress()` - IPアドレス取得
- `getRSSI()` - WiFi信号強度取得
- `getSSID()` - 接続中のSSID取得
- `printStatus()` - 詳細ステータス表示

## OnboardLEDクラスAPIリファレンス

### 初期化
- `begin()` - LED初期化

### 基本制御
- `turnOn()` - LED点灯
- `turnOff()` - LED消灯
- `toggle()` - 状態切り替え

### 点滅制御
- `setBlink(pattern)` - 点滅パターン設定
  - `BLINK_OFF` - 消灯
  - `BLINK_ON` - 常時点灯
  - `BLINK_SLOW` - ゆっくり点滅（1秒）
  - `BLINK_NORMAL` - 通常点滅（500ms）
  - `BLINK_FAST` - 高速点滅（200ms）
  - `BLINK_HEARTBEAT` - ハートビート（2回短い点滅）
  - `BLINK_SOS` - SOSモールス信号
  - `BLINK_CUSTOM` - カスタムパターン
- `setCustomBlink(onTime, offTime)` - カスタム点滅設定
- `stopBlink()` - 点滅停止

### 一時点滅
- `flashTimes(count, duration)` - 指定回数点滅

### ステータス
- `isOn()` - 現在のLED状態
- `getState()` - LED状態取得
- `getCurrentPattern()` - 現在の点滅パターン

### PWM制御（ESP32のみ）
- `setBrightness(brightness)` - 明度設定（0-255）
- `getBrightness()` - 現在の明度取得

### デバッグ
- `printStatus()` - 詳細ステータス表示

### メインループ
- `update()` - メインループで呼び出し（必須）

## 設定パラメータ

### 周波数帯
- 日本: 920-928 MHz（推奨: 928.0 MHz）
- アメリカ: 902-928 MHz（推奨: 915.0 MHz）
- ヨーロッパ: 863-870 MHz（推奨: 868.0 MHz）

### 拡散率（Spreading Factor）
- SF7-SF12 (7-12)
- 高い値ほど通信距離が長く、データレートが低い

### 帯域幅（Bandwidth）
- 7.8, 10.4, 15.6, 20.8, 31.25, 41.7, 62.5, 125, 250, 500 kHz
- 狭い帯域幅ほど感度が良く、通信距離が長い

### 符号化率（Coding Rate）
- 5-8 (4/5, 4/6, 4/7, 4/8)
- 高い値ほどエラー訂正能力が高い

## トラブルシューティング

### 初期化エラー
1. ピン接続を確認
2. RadioLibライブラリがインストールされているか確認
3. SX1262モジュールの電源電圧を確認

### LEDコンパイルエラー
ESP32のArduino Coreバージョンによって、LEDC関数の名前が変更されています：

**エラー例**: `'ledcSetup' was not declared in this scope`

**解決方法**:
1. `OnboardLED.h`の先頭に以下のどちらかを追加：
   - `#define USE_OLD_LEDC_API`（v2.x系の場合）
   - `#define USE_NEW_LEDC_API`（v3.x系の場合）

2. または単純にデジタル制御のみ使用する場合は、PWM機能を無効化

### 通信エラー
1. 両方のノードが同じ設定（周波数、拡散率等）を使用しているか確認
2. アンテナが適切に接続されているか確認
3. 障害物の有無を確認

### 省電力問題
1. スリープモード後は必ずwakeup()を呼び出す
2. ウェイクアップ後はstartReceive()で受信モードを再開

### WiFi接続エラー
1. SSID・パスワードが正確か確認
2. 2.4GHz帯のネットワークを使用（ESP32は5GHz非対応）
3. アクセスポイントが近くにあり、信号強度が十分か確認
4. ネットワークが非表示（ステルス）モードでないか確認

### HTTP通信エラー
1. WiFi接続が確立されているか確認
2. URLが正確で、サーバーがアクセス可能か確認
3. HTTPSの場合、証明書検証をスキップする設定になっているか確認
4. タイムアウト値が適切に設定されているか確認

## ライセンス

このプロジェクトはRadioLibライブラリのサンプルコードを基にしており、同様のライセンス条件に従います。
