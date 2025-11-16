# ESP32-S3 ADC Portal

A stylish web-based ADC monitoring system for ESP32-S3 that creates an open WiFi access point with a real-time voltage display.

## Features

- 📡 Open WiFi Access Point (no password required)
- 🌐 Modern, responsive web interface
- ⚡ Real-time ADC monitoring (updates every 500ms)
- 🎨 Swag gradient design with smooth animations
- 📊 Dual voltage sensing:
  - Pin 7: VBUS sense with voltage divider compensation
  - Pin 4: 3.3V direct sense

## Hardware Setup

### Pin Connections

**Pin 7 (VBUS Sense):**
```
VBUS --[6.8kΩ]-- Pin 7 --[10kΩ]-- GND
```

**Pin 4 (3.3V Sense):**
- Connect to your 3.3V source to monitor

## Installation

1. Open `ESP32_ADC_Portal.ino` in Arduino IDE
2. Select board: **ESP32S3 Dev Module**
3. Configure board settings:
   - USB CDC On Boot: Enabled
   - Flash Size: 4MB (or your module's size)
   - Partition Scheme: Default 4MB with spiffs
4. Upload to your ESP32-S3

## Usage

1. Upload the sketch to your ESP32-S3
2. Open Serial Monitor (115200 baud) to see the AP IP address
3. Connect to WiFi network: **ESP32-ADC-Portal**
4. Open browser and navigate to: `http://192.168.4.1`
5. View real-time ADC values and voltages!

## Voltage Calculations

### Pin 7 (VBUS with voltage divider):
- Voltage divider ratio: (6.8k + 10k) / 10k = 1.68
- Measured voltage = (ADC / 4095) × 3.3V
- Actual VBUS = Measured voltage × 1.68

### Pin 4 (Direct sense):
- Direct voltage = (ADC / 4095) × 3.3V

## Configuration

You can customize the WiFi SSID by modifying:
```cpp
const char* ssid = "ESP32-ADC-Portal";
```

## Dependencies

- WiFi.h (included with ESP32 core)
- WebServer.h (included with ESP32 core)

No external libraries required!

## Troubleshooting

- **Can't see WiFi network**: Check serial monitor for errors, ensure ESP32 is powered properly
- **Can't access web page**: Make sure you're connected to the ESP32-ADC-Portal network
- **ADC readings seem wrong**: Verify ADC attenuation setting matches your voltage range
- **Voltage divider calculation off**: Double-check resistor values (6.8k and 10k)

## License

Free to use and modify!
