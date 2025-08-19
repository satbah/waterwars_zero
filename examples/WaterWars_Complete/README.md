# WaterWars Complete System Example

This example demonstrates the complete WaterWars IoT system that integrates:

- **LoRa Communication**: Long-range wireless data transmission using SX1262
- **WiFi Connectivity**: Internet reporting and cloud data upload
- **Water Level Monitoring**: Ultrasonic sensor (AM0221) for precise water level measurement
- **LED Status Indication**: Visual feedback for system status and water levels

## Features

### Real-time Water Monitoring
- Continuous water level measurement every 2 seconds
- Distance measurement with filtering and averaging
- Water level percentage calculation
- Tank height calibration support

### Dual Communication Systems
- **LoRa**: Transmits water data every 10 seconds to other nodes
- **WiFi**: Reports to cloud server every 30 seconds
- Data relay capability (receive LoRa data and forward via WiFi)

### Intelligent LED Status
- **Heartbeat**: Normal water levels (20-80%)
- **Fast Blink**: High water level (>80%) or system issues
- **Slow Blink**: Low water level (<20%)
- **SOS Pattern**: Multiple system errors

### Comprehensive Monitoring
- Real-time statistics tracking
- Error counting and reporting
- System health monitoring
- Serial command interface

## Hardware Setup

### Pin Connections

**LoRa SX1262 Module:**
```
CS    -> GPIO 8
SCK   -> GPIO 9
MOSI  -> GPIO 10
MISO  -> GPIO 11
RESET -> GPIO 12
BUSY  -> GPIO 13
DIO1  -> GPIO 14
```

**AM0221 Water Level Sensor:**
```
RX    -> GPIO 6  (ESP32 TX)
TX    -> GPIO 7  (ESP32 RX)
ECHO  -> GPIO 5
VCC   -> 5V
GND   -> GND
```

**LED:**
```
Onboard LED -> GPIO 35
```

## Configuration

### Network Settings
- **WiFi SSID**: "Mimas"
- **WiFi Password**: "08037378086"
- **Node ID**: "WW001" (modify as needed)

### Server Endpoints
The system reports to these HTTP endpoints:
- Water data: `http://192.168.1.4:3000/api/water-data`
- System status: `http://192.168.1.4:3000/api/node-status`

Update these URLs in the code to match your server setup.

### Tank Configuration
```cpp
waterSensor.setTankHeight(2000.0);   // 2 meter tank height
waterSensor.setMaxDistance(2500.0);  // 2.5 meter max range
waterSensor.setMinDistance(50.0);    // 5 cm min range
```

## Serial Commands

The system provides an interactive serial interface:

- `status` - Display complete system status
- `water` - Show water sensor details and measurements
- `lora` - Display LoRa communication statistics
- `wifi` - Show WiFi connection status and report count
- `help` - List all available commands

## Data Formats

### Water Data JSON (LoRa)
```json
{
  "node": "WW001",
  "water_level": 1250.5,
  "percentage": 62.5,
  "timestamp": 123456789
}
```

### Water Data JSON (WiFi)
```json
{
  "node_id": "WW001",
  "sensor_id": "AM0221",
  "distance": 749.5,
  "water_level": 1250.5,
  "percentage": 62.5,
  "timestamp": 123456789,
  "status": "OK"
}
```

### System Status JSON
```json
{
  "node_id": "WW001",
  "lora_ready": true,
  "wifi_ready": true,
  "sensor_ready": true,
  "water_measurements": 1500,
  "lora_transmissions": 150,
  "wifi_reports": 50,
  "system_errors": 2,
  "uptime": 300000,
  "free_heap": 234567
}
```

## System Behavior

### Startup Sequence
1. Initialize LED for status indication
2. Initialize water level sensor with calibration
3. Connect to WiFi network
4. Initialize LoRa communication
5. Begin continuous monitoring loops

### Operational Modes
- **Sensor Mode**: Continuous water level monitoring
- **Communication Mode**: Dual LoRa/WiFi reporting
- **Relay Mode**: Forward received LoRa data via WiFi
- **Status Mode**: LED indication and serial monitoring

### Error Handling
- Automatic WiFi reconnection
- LoRa transmission retry logic
- Sensor measurement validation
- Error counting and reporting
- LED status indication for system health

## Dependencies

Make sure these libraries are installed:
- **RadioLib**: For SX1262 LoRa communication
- **WiFi**: ESP32 built-in WiFi library
- **HTTPClient**: ESP32 built-in HTTP client

## Usage

1. Install all required libraries
2. Update configuration values (WiFi credentials, server URLs, tank height)
3. Upload to ESP32
4. Monitor via Serial at 115200 baud
5. Use serial commands to check system status

The system will automatically begin monitoring and reporting once initialized.
