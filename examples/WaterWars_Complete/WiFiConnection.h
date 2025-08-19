/*
  WiFiConnection.h - ESP32 WiFi and HTTP communication class
  
  This class provides a simple interface for WiFi connection management
  and HTTP client functionality for ESP32 devices.
  
  Features:
  - WiFi connection management with auto-reconnection
  - HTTP GET and POST requests
  - Connection status monitoring
  - Error handling and recovery
  
  Created for Water Wars project
*/

#ifndef WIFICONNECTION_H
#define WIFICONNECTION_H

#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <Arduino.h>

// Connection status enumeration
enum WiFiStatus {
  WIFI_DISCONNECTED = 0,
  WIFI_CONNECTING = 1,
  WIFI_CONNECTED = 2,
  WIFI_CONNECTION_FAILED = 3,
  WIFI_CONNECTION_LOST = 4
};

// HTTP response structure
struct HTTPResponse {
  int statusCode;
  String body;
  bool success;
};

class WiFiConnection {
public:
  // Constructor
  WiFiConnection();
  
  // Destructor
  ~WiFiConnection();
  
  // Initialization
  bool begin();
  
  // WiFi connection management
  bool connect(const char* ssid, const char* passkey);
  bool connect(); // Connect with default credentials
  void disconnect();
  bool isConnected();
  WiFiStatus getStatus();
  
  // Connection monitoring
  void update(); // Call in main loop for auto-reconnection
  void setAutoReconnect(bool enable);
  
  // HTTP client methods
  HTTPResponse httpGet(const char* url);
  HTTPResponse httpPost(const char* url, const char* body);
  HTTPResponse httpPost(const char* url, const char* body, const char* contentType);
  
  // Configuration
  void setTimeout(int timeoutMs);
  void setUserAgent(const char* userAgent);
  void addHeader(const char* name, const char* value);
  void clearHeaders();
  
  // Status and debug
  String getIPAddress();
  int getRSSI();
  String getSSID();
  void printStatus();
  
  // Default credentials
  static const char* DEFAULT_SSID;
  static const char* DEFAULT_PASSKEY;

private:
  // Internal state
  WiFiStatus currentStatus;
  bool autoReconnect;
  unsigned long lastConnectionAttempt;
  unsigned long connectionTimeout;
  int reconnectInterval;
  int maxRetries;
  int retryCount;
  
  // Connection credentials
  String ssid;
  String passkey;
  
  // HTTP client settings
  int httpTimeout;
  String userAgent;
  std::vector<std::pair<String, String>> customHeaders;
  
  // Internal methods
  bool performConnection();
  void updateConnectionStatus();
  HTTPResponse performHttpRequest(const char* method, const char* url, const char* body = nullptr, const char* contentType = nullptr);
  void printConnectionInfo();
  
  // Static callback for WiFi events
  static void onWiFiEvent(WiFiEvent_t event);
  static WiFiConnection* instance;
};

#endif // WIFICONNECTION_H
