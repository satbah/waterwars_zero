/*
  WiFiConnection.cpp - ESP32 WiFi and HTTP communication class implementation
  
  Created for Water Wars project
*/

#include "WiFiConnection.h"

// Default credentials
//const char* WiFiConnection::DEFAULT_SSID = "aterm-edde1f";
//const char* WiFiConnection::DEFAULT_PASSKEY = "03420f423a11e";
const char* WiFiConnection::DEFAULT_SSID = "Mimas";
const char* WiFiConnection::DEFAULT_PASSKEY = "08037378086";

// Static instance for event handling
WiFiConnection* WiFiConnection::instance = nullptr;

WiFiConnection::WiFiConnection() {
  currentStatus = WIFI_DISCONNECTED;
  autoReconnect = true;
  lastConnectionAttempt = 0;
  connectionTimeout = 10000; // 10 seconds
  reconnectInterval = 5000;  // 5 seconds
  maxRetries = 3;
  retryCount = 0;
  
  httpTimeout = 10000; // 10 seconds
  userAgent = "ESP32-WaterWars/1.0";
  
  // Set static instance for event handling
  instance = this;
}

WiFiConnection::~WiFiConnection() {
  disconnect();
  instance = nullptr;
}

bool WiFiConnection::begin() {
  Serial.println(F("[WiFiConnection] Initializing WiFi..."));
  
  // Initialize WiFi in station mode
  WiFi.mode(WIFI_STA);
  
  // Set event handler
  WiFi.onEvent(onWiFiEvent);
  
  Serial.println(F("[WiFiConnection] WiFi initialization complete"));
  return true;
}

bool WiFiConnection::connect(const char* ssid, const char* passkey) {
  this->ssid = String(ssid);
  this->passkey = String(passkey);
  
  Serial.print(F("[WiFiConnection] Connecting to: "));
  Serial.println(ssid);
  
  return performConnection();
}

bool WiFiConnection::connect() {
  return connect(DEFAULT_SSID, DEFAULT_PASSKEY);
}

bool WiFiConnection::performConnection() {
  if (currentStatus == WIFI_CONNECTING) {
    Serial.println(F("[WiFiConnection] Already connecting..."));
    return false;
  }
  
  currentStatus = WIFI_CONNECTING;
  lastConnectionAttempt = millis();
  
  // Start connection
  WiFi.begin(ssid.c_str(), passkey.c_str());
  
  // Wait for connection
  unsigned long startTime = millis();
  while (WiFi.status() != WL_CONNECTED && 
         (millis() - startTime) < connectionTimeout) {
    delay(100);
    Serial.print(".");
  }
  Serial.println();
  
  if (WiFi.status() == WL_CONNECTED) {
    currentStatus = WIFI_CONNECTED;
    retryCount = 0;
    printConnectionInfo();
    return true;
  } else {
    currentStatus = WIFI_CONNECTION_FAILED;
    retryCount++;
    Serial.println(F("[WiFiConnection] Connection failed"));
    return false;
  }
}

void WiFiConnection::disconnect() {
  Serial.println(F("[WiFiConnection] Disconnecting..."));
  WiFi.disconnect();
  currentStatus = WIFI_DISCONNECTED;
  retryCount = 0;
}

bool WiFiConnection::isConnected() {
  return (WiFi.status() == WL_CONNECTED && currentStatus == WIFI_CONNECTED);
}

WiFiStatus WiFiConnection::getStatus() {
  return currentStatus;
}

void WiFiConnection::update() {
  updateConnectionStatus();
  
  // Auto-reconnection logic
  if (autoReconnect && 
      currentStatus != WIFI_CONNECTED && 
      currentStatus != WIFI_CONNECTING &&
      retryCount < maxRetries &&
      (millis() - lastConnectionAttempt) > reconnectInterval) {
    
    Serial.println(F("[WiFiConnection] Attempting auto-reconnection..."));
    performConnection();
  }
}

void WiFiConnection::setAutoReconnect(bool enable) {
  autoReconnect = enable;
  Serial.print(F("[WiFiConnection] Auto-reconnect: "));
  Serial.println(enable ? "ENABLED" : "DISABLED");
}

void WiFiConnection::updateConnectionStatus() {
  if (WiFi.status() != WL_CONNECTED && currentStatus == WIFI_CONNECTED) {
    currentStatus = WIFI_CONNECTION_LOST;
    Serial.println(F("[WiFiConnection] Connection lost"));
  }
}

HTTPResponse WiFiConnection::httpGet(const char* url) {
  return performHttpRequest("GET", url);
}

HTTPResponse WiFiConnection::httpPost(const char* url, const char* body) {
  return performHttpRequest("POST", url, body, "application/json");
}

HTTPResponse WiFiConnection::httpPost(const char* url, const char* body, const char* contentType) {
  return performHttpRequest("POST", url, body, contentType);
}

HTTPResponse WiFiConnection::performHttpRequest(const char* method, const char* url, const char* body, const char* contentType) {
  HTTPResponse response;
  response.success = false;
  response.statusCode = -1;
  response.body = "";
  
  if (!isConnected()) {
    Serial.println(F("[WiFiConnection] HTTP request failed: Not connected to WiFi"));
    response.body = "WiFi not connected";
    return response;
  }
  
  HTTPClient http;
  
  Serial.print(F("[WiFiConnection] HTTP "));
  Serial.print(method);
  Serial.print(F(" request to: "));
  Serial.println(url);
  
  // Initialize HTTP client
  if (strncmp(url, "https://", 8) == 0) {
    // HTTPS request
    WiFiClientSecure* client = new WiFiClientSecure();
    client->setInsecure(); // Skip certificate validation for simplicity
    http.begin(*client, url);
  } else {
    // HTTP request
    http.begin(url);
  }
  
  // Set timeout
  http.setTimeout(httpTimeout);
  
  // Set user agent
  http.setUserAgent(userAgent);
  
  // Add custom headers
  for (const auto& header : customHeaders) {
    http.addHeader(header.first, header.second);
  }
  
  // Set content type for POST requests
  if (body && contentType) {
    http.addHeader("Content-Type", contentType);
  }
  
  // Perform request
  int httpResponseCode;
  if (strcmp(method, "GET") == 0) {
    httpResponseCode = http.GET();
  } else if (strcmp(method, "POST") == 0) {
    httpResponseCode = http.POST(body ? body : "");
  } else {
    Serial.println(F("[WiFiConnection] Unsupported HTTP method"));
    http.end();
    return response;
  }
  
  response.statusCode = httpResponseCode;
  
  if (httpResponseCode > 0) {
    response.body = http.getString();
    response.success = (httpResponseCode >= 200 && httpResponseCode < 300);
    
    Serial.print(F("[WiFiConnection] HTTP Response Code: "));
    Serial.println(httpResponseCode);
    Serial.print(F("[WiFiConnection] Response Length: "));
    Serial.println(response.body.length());
  } else {
    Serial.print(F("[WiFiConnection] HTTP Error: "));
    Serial.println(http.errorToString(httpResponseCode));
    response.body = http.errorToString(httpResponseCode);
  }
  
  http.end();
  return response;
}

void WiFiConnection::setTimeout(int timeoutMs) {
  httpTimeout = timeoutMs;
  Serial.print(F("[WiFiConnection] HTTP timeout set to: "));
  Serial.print(timeoutMs);
  Serial.println(F("ms"));
}

void WiFiConnection::setUserAgent(const char* userAgent) {
  this->userAgent = String(userAgent);
  Serial.print(F("[WiFiConnection] User-Agent set to: "));
  Serial.println(userAgent);
}

void WiFiConnection::addHeader(const char* name, const char* value) {
  customHeaders.push_back(std::make_pair(String(name), String(value)));
  Serial.print(F("[WiFiConnection] Added header: "));
  Serial.print(name);
  Serial.print(F(" = "));
  Serial.println(value);
}

void WiFiConnection::clearHeaders() {
  customHeaders.clear();
  Serial.println(F("[WiFiConnection] Custom headers cleared"));
}

String WiFiConnection::getIPAddress() {
  if (isConnected()) {
    return WiFi.localIP().toString();
  }
  return "0.0.0.0";
}

int WiFiConnection::getRSSI() {
  if (isConnected()) {
    return WiFi.RSSI();
  }
  return 0;
}

String WiFiConnection::getSSID() {
  if (isConnected()) {
    return WiFi.SSID();
  }
  return "";
}

void WiFiConnection::printStatus() {
  Serial.println(F("=== WiFi Connection Status ==="));
  Serial.print(F("Status: "));
  
  switch (currentStatus) {
    case WIFI_DISCONNECTED:
      Serial.println(F("DISCONNECTED"));
      break;
    case WIFI_CONNECTING:
      Serial.println(F("CONNECTING"));
      break;
    case WIFI_CONNECTED:
      Serial.println(F("CONNECTED"));
      break;
    case WIFI_CONNECTION_FAILED:
      Serial.println(F("CONNECTION_FAILED"));
      break;
    case WIFI_CONNECTION_LOST:
      Serial.println(F("CONNECTION_LOST"));
      break;
  }
  
  if (isConnected()) {
    Serial.print(F("SSID: "));
    Serial.println(getSSID());
    Serial.print(F("IP Address: "));
    Serial.println(getIPAddress());
    Serial.print(F("RSSI: "));
    Serial.print(getRSSI());
    Serial.println(F(" dBm"));
  }
  
  Serial.print(F("Auto-reconnect: "));
  Serial.println(autoReconnect ? "ENABLED" : "DISABLED");
  Serial.print(F("Retry count: "));
  Serial.print(retryCount);
  Serial.print(F("/"));
  Serial.println(maxRetries);
  Serial.println(F("============================="));
}

void WiFiConnection::printConnectionInfo() {
  Serial.println(F("[WiFiConnection] Connected successfully!"));
  Serial.print(F("IP Address: "));
  Serial.println(WiFi.localIP());
  Serial.print(F("Gateway: "));
  Serial.println(WiFi.gatewayIP());
  Serial.print(F("DNS: "));
  Serial.println(WiFi.dnsIP());
  Serial.print(F("RSSI: "));
  Serial.print(WiFi.RSSI());
  Serial.println(F(" dBm"));
}

void WiFiConnection::onWiFiEvent(WiFiEvent_t event) {
  if (!instance) return;
  
  switch (event) {
    case ARDUINO_EVENT_WIFI_STA_START:
      Serial.println(F("[WiFiConnection] WiFi Started"));
      break;
    case ARDUINO_EVENT_WIFI_STA_CONNECTED:
      Serial.println(F("[WiFiConnection] WiFi Connected"));
      break;
    case ARDUINO_EVENT_WIFI_STA_GOT_IP:
      Serial.println(F("[WiFiConnection] Got IP Address"));
      instance->currentStatus = WIFI_CONNECTED;
      break;
    case ARDUINO_EVENT_WIFI_STA_DISCONNECTED:
      Serial.println(F("[WiFiConnection] WiFi Disconnected"));
      if (instance->currentStatus == WIFI_CONNECTED) {
        instance->currentStatus = WIFI_CONNECTION_LOST;
      }
      break;
    default:
      break;
  }
}
