/**
 * ============================================================================
 * ESP32 Smart Home - Simple 2-Relay Control with DHT11
 * ============================================================================
 * 
 * Description: Clean, beginner-friendly code for controlling 2 relays and
 *              reading DHT11 temperature sensor via mobile web interface.
 * 
 * Features:
 * - Control 2 relays (Light, Fan) from mobile browser
 * - Read temperature from DHT11 sensor
 * - Automatic Wi-Fi reconnection
 * - Invalid sensor value filtering
 * - Responsive web interface
 * 
 * Hardware Required:
 * - ESP32 DevKit v1
 * - 2-Channel Relay Module
 * - DHT11 Temperature Sensor
 * - 10kΩ pull-up resistor for DHT11
 * 
 * Author: Embedded Systems Engineer
 * Date: January 2026
 * Version: 1.0
 * ============================================================================
 */

// ============================================================================
// LIBRARY INCLUDES
// ============================================================================
#include <WiFi.h>        // ESP32 WiFi library for network connectivity
#include <WebServer.h>   // Web server library for HTTP handling
#include <DHT.h>         // DHT sensor library (Adafruit DHT sensor library)

// ============================================================================
// CONFIGURATION - CHANGE THESE VALUES
// ============================================================================

// Wi-Fi Credentials - Replace with your network details
const char* WIFI_SSID = "YourWiFiName";      // Your WiFi network name
const char* WIFI_PASSWORD = "YourPassword";   // Your WiFi password

// Hardware Pin Definitions
#define DHT_PIN       15    // GPIO15 - DHT11 data pin (needs 10kΩ pull-up)
#define RELAY1_PIN    12    // GPIO12 - Relay 1 control (Light)
#define RELAY2_PIN    14    // GPIO14 - Relay 2 control (Fan)
#define STATUS_LED    2     // GPIO2  - Built-in LED for status indication

// DHT Sensor Type
#define DHT_TYPE      DHT11 // Using DHT11 sensor (can change to DHT22)

// Validation Limits - Reject sensor readings outside these ranges
#define TEMP_MIN      -10.0 // Minimum valid temperature (°C)
#define TEMP_MAX      60.0  // Maximum valid temperature (°C)

// Timing Constants
#define SENSOR_READ_INTERVAL  2000  // Read sensor every 2 seconds (2000 ms)
#define WIFI_CHECK_INTERVAL   30000 // Check WiFi every 30 seconds (30000 ms)
#define WIFI_CONNECT_TIMEOUT  15000 // WiFi connection timeout (15 seconds)

// ============================================================================
// GLOBAL OBJECTS
// ============================================================================

DHT dht(DHT_PIN, DHT_TYPE);        // DHT sensor object
WebServer server(80);              // Web server on port 80 (HTTP)

// ============================================================================
// SYSTEM STATE STRUCTURE
// ============================================================================
// This structure holds all system variables in one organized place

struct {
    float temperature;          // Current temperature reading (°C)
    bool relay1State;          // Relay 1 state: true=ON, false=OFF
    bool relay2State;          // Relay 2 state: true=ON, false=OFF
    unsigned long lastSensorRead;   // Timestamp of last sensor reading
    unsigned long lastWiFiCheck;    // Timestamp of last WiFi check
    int sensorErrorCount;      // Count of consecutive sensor errors
} systemState;

// ============================================================================
// SETUP FUNCTION - Runs once at startup
// ============================================================================

void setup() {
    // --------------------------------------------------------------------
    // 1. Initialize Serial Communication
    // --------------------------------------------------------------------
    Serial.begin(115200);  // Start serial at 115200 baud rate
    delay(1000);           // Wait for serial to stabilize
    
    Serial.println("\n\n========================================");
    Serial.println("ESP32 Smart Home System Starting...");
    Serial.println("========================================\n");
    
    // --------------------------------------------------------------------
    // 2. Initialize GPIO Pins
    // --------------------------------------------------------------------
    Serial.println("[INIT] Configuring GPIO pins...");
    
    // Set relay pins as outputs
    pinMode(RELAY1_PIN, OUTPUT);
    pinMode(RELAY2_PIN, OUTPUT);
    pinMode(STATUS_LED, OUTPUT);
    
    // Initialize relays to OFF state (HIGH = OFF for active-LOW relays)
    digitalWrite(RELAY1_PIN, HIGH);  // Relay 1 OFF
    digitalWrite(RELAY2_PIN, HIGH);  // Relay 2 OFF
    digitalWrite(STATUS_LED, LOW);   // Status LED OFF
    
    // Initialize system state
    systemState.relay1State = false;          // Relays start OFF
    systemState.relay2State = false;
    systemState.temperature = 0.0;            // Default temperature
    systemState.lastSensorRead = 0;
    systemState.lastWiFiCheck = 0;
    systemState.sensorErrorCount = 0;
    
    Serial.println("[INIT] GPIO configured - All relays OFF");
    
    // --------------------------------------------------------------------
    // 3. Initialize DHT11 Sensor
    // --------------------------------------------------------------------
    Serial.println("[INIT] Starting DHT11 sensor...");
    dht.begin();
    delay(2000);  // DHT11 needs 2 seconds to stabilize after power-on
    Serial.println("[INIT] DHT11 ready");
    
    // --------------------------------------------------------------------
    // 4. Connect to Wi-Fi
    // --------------------------------------------------------------------
    connectToWiFi();
    
    // --------------------------------------------------------------------
    // 5. Setup Web Server Routes
    // --------------------------------------------------------------------
    Serial.println("[INIT] Setting up web server...");
    
    server.on("/", handleRoot);              // Main page
    server.on("/api/status", handleStatus);  // Get sensor data
    server.on("/api/control", HTTP_POST, handleControl); // Control relays
    server.onNotFound(handleNotFound);       // 404 handler
    
    server.begin();  // Start the web server
    Serial.println("[INIT] Web server started on port 80");
    
    // --------------------------------------------------------------------
    // 6. Startup Complete
    // --------------------------------------------------------------------
    Serial.println("\n========================================");
    Serial.println("System Initialization Complete!");
    Serial.println("========================================");
    Serial.print("Web Interface: http://");
    Serial.println(WiFi.localIP());
    Serial.println("========================================\n");
    
    // Blink LED 3 times to indicate successful startup
    for (int i = 0; i < 3; i++) {
        digitalWrite(STATUS_LED, HIGH);
        delay(200);
        digitalWrite(STATUS_LED, LOW);
        delay(200);
    }
}

// ============================================================================
// MAIN LOOP - Runs continuously
// ============================================================================

void loop() {
    // Get current time (milliseconds since boot)
    unsigned long currentTime = millis();
    
    // --------------------------------------------------------------------
    // 1. Handle Web Server Requests
    // --------------------------------------------------------------------
    // Process any incoming HTTP requests from mobile/browser
    server.handleClient();
    
    // --------------------------------------------------------------------
    // 2. Read Sensor Periodically
    // --------------------------------------------------------------------
    // Check if it's time to read the sensor (every 2 seconds)
    if (currentTime - systemState.lastSensorRead >= SENSOR_READ_INTERVAL) {
        readTemperatureSensor();
        systemState.lastSensorRead = currentTime;
    }
    
    // --------------------------------------------------------------------
    // 3. Check Wi-Fi Connection
    // --------------------------------------------------------------------
    // Check if it's time to verify WiFi (every 30 seconds)
    if (currentTime - systemState.lastWiFiCheck >= WIFI_CHECK_INTERVAL) {
        checkWiFiConnection();
        systemState.lastWiFiCheck = currentTime;
    }
    
    // --------------------------------------------------------------------
    // 4. Update Status LED
    // --------------------------------------------------------------------
    // Blink LED slowly if WiFi connected, fast if disconnected
    static unsigned long lastLedBlink = 0;
    unsigned long blinkInterval = (WiFi.status() == WL_CONNECTED) ? 2000 : 500;
    
    if (currentTime - lastLedBlink >= blinkInterval) {
        digitalWrite(STATUS_LED, !digitalRead(STATUS_LED));  // Toggle LED
        lastLedBlink = currentTime;
    }
    
    // Small delay to prevent watchdog timer issues
    delay(10);
}

// ============================================================================
// WI-FI FUNCTIONS
// ============================================================================

/**
 * Connect to Wi-Fi Network
 * Attempts to connect to the WiFi network specified in configuration.
 * Waits up to 15 seconds for connection, then reports success or failure.
 */
void connectToWiFi() {
    Serial.println("[WiFi] Connecting to WiFi...");
    Serial.print("[WiFi] SSID: ");
    Serial.println(WIFI_SSID);
    
    // Set WiFi mode to Station (client) mode
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    
    // Wait for connection with timeout
    unsigned long startAttempt = millis();
    
    while (WiFi.status() != WL_CONNECTED && 
           millis() - startAttempt < WIFI_CONNECT_TIMEOUT) {
        delay(500);
        Serial.print(".");
        digitalWrite(STATUS_LED, !digitalRead(STATUS_LED));  // Blink during connection
    }
    
    // Check if connection was successful
    if (WiFi.status() == WL_CONNECTED) {
        Serial.println("\n[WiFi] Connected successfully!");
        Serial.print("[WiFi] IP Address: ");
        Serial.println(WiFi.localIP());
        Serial.print("[WiFi] Signal Strength: ");
        Serial.print(WiFi.RSSI());
        Serial.println(" dBm");
        digitalWrite(STATUS_LED, HIGH);  // LED ON when connected
    } else {
        Serial.println("\n[WiFi] Connection FAILED!");
        Serial.println("[WiFi] System will continue trying to reconnect...");
        digitalWrite(STATUS_LED, LOW);
    }
}

/**
 * Check Wi-Fi Connection Status
 * Verifies WiFi is still connected. If disconnected, attempts to reconnect.
 */
void checkWiFiConnection() {
    if (WiFi.status() != WL_CONNECTED) {
        Serial.println("[WiFi] Connection lost! Attempting to reconnect...");
        connectToWiFi();
    } else {
        // WiFi is connected - optionally log status
        Serial.print("[WiFi] Connected OK - Signal: ");
        Serial.print(WiFi.RSSI());
        Serial.println(" dBm");
    }
}

// ============================================================================
// SENSOR FUNCTIONS
// ============================================================================

/**
 * Read Temperature from DHT11 Sensor
 * Reads temperature, validates it, and updates system state.
 * Ignores invalid readings (NaN, out of range).
 */
void readTemperatureSensor() {
    // Read temperature from DHT11
    float temp = dht.readTemperature();
    
    // --------------------------------------------------------------------
    // Validate Sensor Reading
    // --------------------------------------------------------------------
    // Check for three types of invalid readings:
    // 1. NaN (Not a Number) - sensor communication failed
    // 2. Below minimum valid temperature
    // 3. Above maximum valid temperature
    
    if (isnan(temp)) {
        // Sensor returned NaN - communication error
        systemState.sensorErrorCount++;
        Serial.println("[SENSOR] ERROR: Failed to read from DHT11 (NaN)");
        Serial.println("[SENSOR] Check wiring and 10kΩ pull-up resistor");
        return;  // Exit without updating temperature
    }
    
    if (temp < TEMP_MIN || temp > TEMP_MAX) {
        // Reading is outside valid range
        systemState.sensorErrorCount++;
        Serial.print("[SENSOR] ERROR: Invalid temperature reading: ");
        Serial.print(temp);
        Serial.println("°C (out of valid range)");
        return;  // Exit without updating temperature
    }
    
    // --------------------------------------------------------------------
    // Valid Reading - Update System State
    // --------------------------------------------------------------------
    systemState.temperature = temp;
    systemState.sensorErrorCount = 0;  // Reset error counter on success
    
    // Log reading every 10 seconds (every 5th reading at 2-second interval)
    static int readCount = 0;
    readCount++;
    if (readCount >= 5) {
        Serial.print("[SENSOR] Temperature: ");
        Serial.print(systemState.temperature, 1);  // 1 decimal place
        Serial.println("°C");
        readCount = 0;
    }
}

// ============================================================================
// WEB SERVER HANDLER FUNCTIONS
// ============================================================================

/**
 * Handle Root URL (/)
 * Serves the main HTML page with mobile-friendly interface
 */
void handleRoot() {
    Serial.println("[WEB] Serving main page");
    
    // HTML page with inline CSS and JavaScript
    String html = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>ESP32 Smart Home</title>
    <style>
        /* ===== Global Styles ===== */
        * {
            margin: 0;
            padding: 0;
            box-sizing: border-box;
        }
        
        body {
            font-family: 'Segoe UI', Arial, sans-serif;
            background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
            color: #fff;
            padding: 20px;
            min-height: 100vh;
        }
        
        .container {
            max-width: 500px;
            margin: 0 auto;
        }
        
        h1 {
            text-align: center;
            margin-bottom: 30px;
            font-size: 2em;
            text-shadow: 2px 2px 4px rgba(0,0,0,0.3);
        }
        
        /* ===== Card Styles ===== */
        .card {
            background: rgba(255, 255, 255, 0.15);
            backdrop-filter: blur(10px);
            border-radius: 15px;
            padding: 20px;
            margin-bottom: 20px;
            box-shadow: 0 8px 32px rgba(0, 0, 0, 0.2);
        }
        
        .card h2 {
            margin-bottom: 15px;
            font-size: 1.3em;
        }
        
        /* ===== Temperature Display ===== */
        .temp-display {
            text-align: center;
            font-size: 3em;
            font-weight: bold;
            margin: 20px 0;
            text-shadow: 2px 2px 4px rgba(0,0,0,0.3);
        }
        
        .temp-label {
            text-align: center;
            font-size: 1.2em;
            opacity: 0.9;
        }
        
        /* ===== Button Styles ===== */
        .relay-control {
            margin-bottom: 15px;
        }
        
        .relay-label {
            display: block;
            margin-bottom: 8px;
            font-size: 1.1em;
        }
        
        button {
            width: 100%;
            padding: 15px;
            font-size: 1.1em;
            font-weight: bold;
            border: none;
            border-radius: 10px;
            cursor: pointer;
            transition: all 0.3s ease;
            box-shadow: 0 4px 8px rgba(0,0,0,0.2);
        }
        
        button:active {
            transform: translateY(2px);
            box-shadow: 0 2px 4px rgba(0,0,0,0.2);
        }
        
        button.on {
            background: #4CAF50;
            color: white;
        }
        
        button.off {
            background: #f44336;
            color: white;
        }
        
        /* ===== Status Indicator ===== */
        .status {
            text-align: center;
            margin-top: 20px;
            font-size: 0.9em;
            opacity: 0.8;
        }
        
        .online {
            color: #4CAF50;
        }
        
        .offline {
            color: #ff9800;
        }
    </style>
</head>
<body>
    <div class="container">
        <h1>🏠 ESP32 Smart Home</h1>
        
        <!-- Temperature Card -->
        <div class="card">
            <h2>🌡️ Temperature</h2>
            <div class="temp-display" id="temperature">--</div>
            <div class="temp-label">°C</div>
        </div>
        
        <!-- Control Card -->
        <div class="card">
            <h2>🎛️ Device Control</h2>
            
            <!-- Relay 1 Control -->
            <div class="relay-control">
                <div class="relay-label">💡 Light</div>
                <button id="relay1" onclick="toggleRelay(1)">OFF</button>
            </div>
            
            <!-- Relay 2 Control -->
            <div class="relay-control">
                <div class="relay-label">🌀 Fan</div>
                <button id="relay2" onclick="toggleRelay(2)">OFF</button>
            </div>
        </div>
        
        <!-- Status -->
        <div class="status">
            <span id="status-text">Last Update: Never</span>
        </div>
    </div>
    
    <script>
        // ===== Update System Status =====
        function updateStatus() {
            fetch('/api/status')
                .then(response => response.json())
                .then(data => {
                    // Update temperature display
                    document.getElementById('temperature').textContent = 
                        data.temperature.toFixed(1);
                    
                    // Update relay 1 button
                    const relay1Btn = document.getElementById('relay1');
                    if (data.relay1) {
                        relay1Btn.className = 'on';
                        relay1Btn.textContent = 'ON';
                    } else {
                        relay1Btn.className = 'off';
                        relay1Btn.textContent = 'OFF';
                    }
                    
                    // Update relay 2 button
                    const relay2Btn = document.getElementById('relay2');
                    if (data.relay2) {
                        relay2Btn.className = 'on';
                        relay2Btn.textContent = 'ON';
                    } else {
                        relay2Btn.className = 'off';
                        relay2Btn.textContent = 'OFF';
                    }
                    
                    // Update status text
                    const now = new Date().toLocaleTimeString();
                    document.getElementById('status-text').textContent = 
                        'Last Update: ' + now;
                    document.getElementById('status-text').className = 'online';
                })
                .catch(error => {
                    console.error('Error:', error);
                    document.getElementById('status-text').textContent = 
                        'Connection Error!';
                    document.getElementById('status-text').className = 'offline';
                });
        }
        
        // ===== Toggle Relay =====
        function toggleRelay(relayNum) {
            fetch('/api/control', {
                method: 'POST',
                headers: {
                    'Content-Type': 'application/x-www-form-urlencoded',
                },
                body: 'relay=' + relayNum + '&action=toggle'
            })
            .then(response => response.json())
            .then(data => {
                console.log('Control response:', data);
                updateStatus();  // Update UI immediately
            })
            .catch(error => {
                console.error('Control error:', error);
                alert('Failed to control relay. Check connection.');
            });
        }
        
        // ===== Initialize =====
        // Update status immediately on page load
        updateStatus();
        
        // Update status every 2 seconds
        setInterval(updateStatus, 2000);
    </script>
</body>
</html>
)rawliteral";
    
    server.send(200, "text/html", html);
}

/**
 * Handle Status API (/api/status)
 * Returns current system state as JSON
 */
void handleStatus() {
    // Build JSON response manually (simple approach)
    String json = "{";
    json += "\"temperature\":" + String(systemState.temperature, 1) + ",";
    json += "\"relay1\":" + String(systemState.relay1State ? "true" : "false") + ",";
    json += "\"relay2\":" + String(systemState.relay2State ? "true" : "false");
    json += "}";
    
    server.send(200, "application/json", json);
}

/**
 * Handle Control API (/api/control)
 * Processes relay control commands from mobile app
 */
void handleControl() {
    // Check if required parameters are present
    if (!server.hasArg("relay") || !server.hasArg("action")) {
        server.send(400, "application/json", "{\"error\":\"Missing parameters\"}");
        return;
    }
    
    // Parse parameters
    int relayNum = server.arg("relay").toInt();   // Which relay (1 or 2)
    String action = server.arg("action");          // Action (toggle, on, off)
    
    Serial.print("[CONTROL] Relay ");
    Serial.print(relayNum);
    Serial.print(" - Action: ");
    Serial.println(action);
    
    // --------------------------------------------------------------------
    // Process Relay 1 Command
    // --------------------------------------------------------------------
    if (relayNum == 1) {
        if (action == "toggle") {
            systemState.relay1State = !systemState.relay1State;
        } else if (action == "on") {
            systemState.relay1State = true;
        } else if (action == "off") {
            systemState.relay1State = false;
        }
        
        // Update physical relay (Active-LOW: LOW=ON, HIGH=OFF)
        digitalWrite(RELAY1_PIN, systemState.relay1State ? LOW : HIGH);
        
        Serial.print("[CONTROL] Relay 1 now: ");
        Serial.println(systemState.relay1State ? "ON" : "OFF");
    }
    
    // --------------------------------------------------------------------
    // Process Relay 2 Command
    // --------------------------------------------------------------------
    else if (relayNum == 2) {
        if (action == "toggle") {
            systemState.relay2State = !systemState.relay2State;
        } else if (action == "on") {
            systemState.relay2State = true;
        } else if (action == "off") {
            systemState.relay2State = false;
        }
        
        // Update physical relay (Active-LOW: LOW=ON, HIGH=OFF)
        digitalWrite(RELAY2_PIN, systemState.relay2State ? LOW : HIGH);
        
        Serial.print("[CONTROL] Relay 2 now: ");
        Serial.println(systemState.relay2State ? "ON" : "OFF");
    }
    
    // --------------------------------------------------------------------
    // Invalid Relay Number
    // --------------------------------------------------------------------
    else {
        Serial.println("[CONTROL] ERROR: Invalid relay number");
        server.send(400, "application/json", "{\"error\":\"Invalid relay number\"}");
        return;
    }
    
    // Send success response
    server.send(200, "application/json", "{\"success\":true}");
}

/**
 * Handle 404 Not Found
 * Returns error message for invalid URLs
 */
void handleNotFound() {
    Serial.println("[WEB] 404 - Page not found");
    server.send(404, "text/plain", "404: Page Not Found");
}

// ============================================================================
// END OF CODE
// ============================================================================
