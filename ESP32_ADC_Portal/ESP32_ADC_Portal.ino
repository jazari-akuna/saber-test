#include <WiFi.h>
#include <WebServer.h>
#include <Adafruit_NeoPixel.h>

// NeoPixel configuration
#define LED_PIN 1          // GPIO pin for NeoPixel data
#define LED_COUNT 144      // Number of LEDs in the strip
Adafruit_NeoPixel strip(LED_COUNT, LED_PIN, NEO_GRB + NEO_KHZ800);

// LED state
uint8_t ledRed = 0;
uint8_t ledGreen = 0;
uint8_t ledBlue = 0;
bool ledEnabled = false;

// WiFi credentials
const char* ssid = "ADC-Portal";
const char* password = "";  // Open network

// Pins
const int VBUS_SENSE_PIN = 7;  // Connected via voltage divider
const int V33_SENSE_PIN = 4;   // Direct 3.3V sense

// Voltage divider for VBUS (6.8k to VBUS, 10k to GND)
const float VBUS_DIVIDER_RATIO = 16.8 / 10.0;  // (6.8k + 10k) / 10k

// ADC configuration
const int ADC_RESOLUTION = 4095;  // 12-bit ADC
const float ADC_VREF = 3.3;       // Reference voltage

WebServer server(80);

void setup() {
  Serial.begin(115200);

  // Configure ADC
  analogReadResolution(12);  // 12-bit resolution (0-4095)
  analogSetAttenuation(ADC_11db);  // Full range 0-3.3V

  // Initialize NeoPixel strip
  strip.begin();
  strip.show(); // Initialize all pixels to 'off'
  strip.setBrightness(255); // Set brightness to max
  Serial.println("NeoPixel strip initialized (off)");

  // Temperature sensor is built-in, no initialization needed
  Serial.println("Temperature sensor ready (built-in)");

  // Set up Access Point
  Serial.println("Setting up Access Point...");
  WiFi.softAP(ssid, password);

  IPAddress IP = WiFi.softAPIP();
  Serial.print("AP IP address: ");
  Serial.println(IP);

  // Set up web server routes
  server.on("/", handleRoot);
  server.on("/data", handleData);
  server.on("/led", HTTP_POST, handleLED);

  server.begin();
  Serial.println("HTTP server started");
}

void loop() {
  server.handleClient();
}

void handleRoot() {
  String html = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>ESP32 ADC Monitor</title>
    <style>
        * {
            margin: 0;
            padding: 0;
            box-sizing: border-box;
        }

        body {
            font-family: 'Segoe UI', Tahoma, Geneva, Verdana, sans-serif;
            background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
            min-height: 100vh;
            display: flex;
            justify-content: center;
            align-items: center;
            padding: 20px;
        }

        .container {
            background: rgba(255, 255, 255, 0.95);
            border-radius: 20px;
            padding: 40px;
            box-shadow: 0 20px 60px rgba(0, 0, 0, 0.3);
            max-width: 600px;
            width: 100%;
            backdrop-filter: blur(10px);
        }

        h1 {
            text-align: center;
            color: #333;
            margin-bottom: 10px;
            font-size: 2em;
            background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
            -webkit-background-clip: text;
            -webkit-text-fill-color: transparent;
            background-clip: text;
        }

        .subtitle {
            text-align: center;
            color: #666;
            margin-bottom: 30px;
            font-size: 0.9em;
        }

        .card {
            background: linear-gradient(135deg, #f5f7fa 0%, #c3cfe2 100%);
            border-radius: 15px;
            padding: 25px;
            margin-bottom: 20px;
            box-shadow: 0 4px 15px rgba(0, 0, 0, 0.1);
            transition: transform 0.3s ease, box-shadow 0.3s ease;
        }

        .card:hover {
            transform: translateY(-5px);
            box-shadow: 0 8px 25px rgba(0, 0, 0, 0.15);
        }

        .card-title {
            font-size: 1.3em;
            color: #444;
            margin-bottom: 15px;
            font-weight: 600;
            display: flex;
            align-items: center;
        }

        .icon {
            width: 30px;
            height: 30px;
            margin-right: 10px;
            border-radius: 50%;
            display: flex;
            align-items: center;
            justify-content: center;
            font-size: 1.2em;
        }

        .vbus-icon {
            background: linear-gradient(135deg, #f093fb 0%, #f5576c 100%);
        }

        .v33-icon {
            background: linear-gradient(135deg, #4facfe 0%, #00f2fe 100%);
        }

        .temp-icon {
            background: linear-gradient(135deg, #fa709a 0%, #fee140 100%);
        }

        .led-icon {
            background: linear-gradient(135deg, #30cfd0 0%, #330867 100%);
        }

        .data-row {
            display: flex;
            justify-content: space-between;
            align-items: center;
            margin-bottom: 12px;
            padding: 10px;
            background: rgba(255, 255, 255, 0.7);
            border-radius: 8px;
        }

        .label {
            color: #555;
            font-weight: 500;
        }

        .value {
            font-size: 1.4em;
            font-weight: 700;
            color: #333;
            font-family: 'Courier New', monospace;
        }

        .voltage {
            background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
            -webkit-background-clip: text;
            -webkit-text-fill-color: transparent;
            background-clip: text;
        }

        .adc {
            color: #666;
            font-size: 1.1em;
        }

        .status {
            text-align: center;
            margin-top: 20px;
            padding: 10px;
            border-radius: 10px;
            background: rgba(102, 126, 234, 0.1);
            color: #667eea;
            font-weight: 600;
        }

        .status.connected {
            background: rgba(76, 175, 80, 0.1);
            color: #4caf50;
        }

        @keyframes pulse {
            0%, 100% { opacity: 1; }
            50% { opacity: 0.5; }
        }

        .updating {
            animation: pulse 1s infinite;
        }

        .color-control {
            margin-top: 15px;
        }

        .color-picker-wrapper {
            display: flex;
            align-items: center;
            gap: 15px;
            padding: 15px;
            background: rgba(255, 255, 255, 0.7);
            border-radius: 8px;
            margin-top: 10px;
        }

        .color-picker {
            width: 60px;
            height: 40px;
            border: none;
            border-radius: 5px;
            cursor: pointer;
        }

        .toggle-switch {
            position: relative;
            display: inline-block;
            width: 60px;
            height: 34px;
        }

        .toggle-switch input {
            opacity: 0;
            width: 0;
            height: 0;
        }

        .slider {
            position: absolute;
            cursor: pointer;
            top: 0;
            left: 0;
            right: 0;
            bottom: 0;
            background-color: #ccc;
            transition: .4s;
            border-radius: 34px;
        }

        .slider:before {
            position: absolute;
            content: "";
            height: 26px;
            width: 26px;
            left: 4px;
            bottom: 4px;
            background-color: white;
            transition: .4s;
            border-radius: 50%;
        }

        input:checked + .slider {
            background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
        }

        input:checked + .slider:before {
            transform: translateX(26px);
        }

        .rgb-inputs {
            display: flex;
            gap: 10px;
            flex-wrap: wrap;
        }

        .rgb-input {
            flex: 1;
            min-width: 80px;
        }

        .rgb-input label {
            display: block;
            font-size: 0.8em;
            color: #666;
            margin-bottom: 5px;
        }

        .rgb-input input {
            width: 100%;
            padding: 8px;
            border: 1px solid #ddd;
            border-radius: 5px;
            font-size: 1em;
        }

        @media (max-width: 480px) {
            .container {
                padding: 25px;
            }

            h1 {
                font-size: 1.5em;
            }

            .card {
                padding: 20px;
            }
        }
    </style>
</head>
<body>
    <div class="container">
        <h1>⚡ ESP32-S3 ADC Monitor</h1>
        <div class="subtitle">Real-time Voltage Monitoring</div>

        <div class="card">
            <div class="card-title">
                <div class="icon vbus-icon">🔌</div>
                VBUS Sense (Pin 7)
            </div>
            <div class="data-row">
                <span class="label">Voltage:</span>
                <span class="value voltage" id="vbus-voltage">--</span>
            </div>
            <div class="data-row">
                <span class="label">ADC Value:</span>
                <span class="value adc" id="vbus-adc">--</span>
            </div>
        </div>

        <div class="card">
            <div class="card-title">
                <div class="icon v33-icon">⚙️</div>
                3.3V Sense (Pin 4)
            </div>
            <div class="data-row">
                <span class="label">Voltage:</span>
                <span class="value voltage" id="v33-voltage">--</span>
            </div>
            <div class="data-row">
                <span class="label">ADC Value:</span>
                <span class="value adc" id="v33-adc">--</span>
            </div>
        </div>

        <div class="card">
            <div class="card-title">
                <div class="icon temp-icon">🌡️</div>
                ESP32-S3 Temperature
            </div>
            <div class="data-row">
                <span class="label">Temperature:</span>
                <span class="value voltage" id="temperature">--</span>
            </div>
        </div>

        <div class="card">
            <div class="card-title">
                <div class="icon led-icon">💡</div>
                NeoPixel LED Control (144 LEDs)
            </div>
            <div class="data-row">
                <span class="label">LED Power:</span>
                <label class="toggle-switch">
                    <input type="checkbox" id="led-toggle">
                    <span class="slider"></span>
                </label>
            </div>
            <div class="color-control">
                <div class="color-picker-wrapper">
                    <input type="color" id="color-picker" class="color-picker" value="#000000">
                    <div class="rgb-inputs">
                        <div class="rgb-input">
                            <label>Red</label>
                            <input type="number" id="red-input" min="0" max="255" value="0">
                        </div>
                        <div class="rgb-input">
                            <label>Green</label>
                            <input type="number" id="green-input" min="0" max="255" value="0">
                        </div>
                        <div class="rgb-input">
                            <label>Blue</label>
                            <input type="number" id="blue-input" min="0" max="255" value="0">
                        </div>
                    </div>
                </div>
            </div>
        </div>

        <div class="status" id="status">Connecting...</div>
    </div>

    <script>
        let isUpdatingColor = false;

        function updateData() {
            fetch('/data')
                .then(response => response.json())
                .then(data => {
                    document.getElementById('vbus-voltage').textContent = data.vbus_voltage + ' V';
                    document.getElementById('vbus-adc').textContent = data.vbus_adc;
                    document.getElementById('v33-voltage').textContent = data.v33_voltage + ' V';
                    document.getElementById('v33-adc').textContent = data.v33_adc;
                    document.getElementById('temperature').textContent = data.temperature + ' °C';

                    // Update LED state from server (only if not currently being changed by user)
                    if (!isUpdatingColor) {
                        document.getElementById('led-toggle').checked = data.led_enabled;
                        updateColorInputs(data.led_r, data.led_g, data.led_b);
                    }

                    const status = document.getElementById('status');
                    status.textContent = '✓ Connected - Updating every 500ms';
                    status.className = 'status connected';
                })
                .catch(error => {
                    const status = document.getElementById('status');
                    status.textContent = '✗ Connection Error';
                    status.className = 'status';
                    console.error('Error:', error);
                });
        }

        function updateColorInputs(r, g, b) {
            document.getElementById('red-input').value = r;
            document.getElementById('green-input').value = g;
            document.getElementById('blue-input').value = b;

            const hex = '#' +
                r.toString(16).padStart(2, '0') +
                g.toString(16).padStart(2, '0') +
                b.toString(16).padStart(2, '0');
            document.getElementById('color-picker').value = hex;
        }

        function sendLEDUpdate() {
            isUpdatingColor = true;
            const enabled = document.getElementById('led-toggle').checked;
            const r = parseInt(document.getElementById('red-input').value);
            const g = parseInt(document.getElementById('green-input').value);
            const b = parseInt(document.getElementById('blue-input').value);

            const params = new URLSearchParams({
                enabled: enabled,
                r: r,
                g: g,
                b: b
            });

            fetch('/led?' + params.toString(), { method: 'POST' })
                .then(response => response.json())
                .then(data => {
                    setTimeout(() => { isUpdatingColor = false; }, 100);
                })
                .catch(error => {
                    console.error('LED control error:', error);
                    isUpdatingColor = false;
                });
        }

        // LED toggle handler
        document.getElementById('led-toggle').addEventListener('change', sendLEDUpdate);

        // Color picker handler
        document.getElementById('color-picker').addEventListener('input', function(e) {
            const hex = e.target.value;
            const r = parseInt(hex.substr(1, 2), 16);
            const g = parseInt(hex.substr(3, 2), 16);
            const b = parseInt(hex.substr(5, 2), 16);

            document.getElementById('red-input').value = r;
            document.getElementById('green-input').value = g;
            document.getElementById('blue-input').value = b;

            sendLEDUpdate();
        });

        // RGB input handlers
        ['red-input', 'green-input', 'blue-input'].forEach(id => {
            document.getElementById(id).addEventListener('input', function() {
                const r = parseInt(document.getElementById('red-input').value) || 0;
                const g = parseInt(document.getElementById('green-input').value) || 0;
                const b = parseInt(document.getElementById('blue-input').value) || 0;

                const hex = '#' +
                    r.toString(16).padStart(2, '0') +
                    g.toString(16).padStart(2, '0') +
                    b.toString(16).padStart(2, '0');
                document.getElementById('color-picker').value = hex;

                sendLEDUpdate();
            });
        });

        // Update every 500ms
        setInterval(updateData, 500);

        // Initial update
        updateData();
    </script>
</body>
</html>
)rawliteral";

  server.send(200, "text/html", html);
}

void handleData() {
  // Read ADC values
  int vbus_adc = analogRead(VBUS_SENSE_PIN);
  int v33_adc = analogRead(V33_SENSE_PIN);

  // Calculate voltages
  float vbus_measured = (vbus_adc / (float)ADC_RESOLUTION) * ADC_VREF;
  float vbus_actual = vbus_measured * VBUS_DIVIDER_RATIO;

  float v33_voltage = (v33_adc / (float)ADC_RESOLUTION) * ADC_VREF;

  // Read temperature (Arduino core function for ESP32-S3)
  float temperature = temperatureRead();

  // Create JSON response
  String json = "{";
  json += "\"vbus_adc\":" + String(vbus_adc) + ",";
  json += "\"vbus_voltage\":" + String(vbus_actual, 2) + ",";
  json += "\"v33_adc\":" + String(v33_adc) + ",";
  json += "\"v33_voltage\":" + String(v33_voltage, 2) + ",";
  json += "\"temperature\":" + String(temperature, 1) + ",";
  json += "\"led_enabled\":" + String(ledEnabled ? "true" : "false") + ",";
  json += "\"led_r\":" + String(ledRed) + ",";
  json += "\"led_g\":" + String(ledGreen) + ",";
  json += "\"led_b\":" + String(ledBlue);
  json += "}";

  server.send(200, "application/json", json);

  // Debug output
  Serial.println("=== ADC Reading ===");
  Serial.print("VBUS - ADC: "); Serial.print(vbus_adc);
  Serial.print(" | Measured: "); Serial.print(vbus_measured, 3);
  Serial.print("V | Actual: "); Serial.print(vbus_actual, 2); Serial.println("V");
  Serial.print("3.3V - ADC: "); Serial.print(v33_adc);
  Serial.print(" | Voltage: "); Serial.print(v33_voltage, 2); Serial.println("V");
  Serial.print("Temperature: "); Serial.print(temperature, 1); Serial.println("°C");
}

void handleLED() {
  if (server.hasArg("enabled")) {
    ledEnabled = server.arg("enabled") == "true";
  }
  if (server.hasArg("r")) {
    ledRed = server.arg("r").toInt();
  }
  if (server.hasArg("g")) {
    ledGreen = server.arg("g").toInt();
  }
  if (server.hasArg("b")) {
    ledBlue = server.arg("b").toInt();
  }

  // Update LED strip
  if (ledEnabled) {
    for (int i = 0; i < LED_COUNT; i++) {
      strip.setPixelColor(i, strip.Color(ledRed, ledGreen, ledBlue));
    }
  } else {
    strip.clear();
  }
  strip.show();

  Serial.print("LED Control - Enabled: "); Serial.print(ledEnabled);
  Serial.print(" | RGB: ("); Serial.print(ledRed);
  Serial.print(", "); Serial.print(ledGreen);
  Serial.print(", "); Serial.print(ledBlue); Serial.println(")");

  server.send(200, "application/json", "{\"status\":\"ok\"}");
}
