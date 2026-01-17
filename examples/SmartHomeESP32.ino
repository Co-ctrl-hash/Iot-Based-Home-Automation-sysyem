/**
 * ESP32 Smart Home Automation System
 * Version: 1.0.0
 * Author: Embedded Systems Engineer
 * Description: Production-ready IoT system for home automation
 * 
 * Features:
 * - Temperature & Humidity Monitoring (DHT22)
 * - Motion Detection (PIR Sensor)
 * - Relay Control (Lights/Appliances)
 * - WiFi Connectivity
 * - Web Server Interface
 * - MQTT Support (optional)
 * - Safety Watchdog Timer
 * - Auto-reconnect Logic
 */

#include <WiFi.h>
#include <WebServer.h>
#include <DHT.h>
#include "config.h"

// ==================== HARDWARE DEFINITIONS ====================
#define DHT_PIN           15    // DHT22 sensor data pin
#define DHT_TYPE          DHT22 // DHT sensor type
#define PIR_PIN           13    // PIR motion sensor pin
#define RELAY1_PIN        12    // Relay 1 (Light)
#define RELAY2_PIN        14    // Relay 2 (Fan)
#define RELAY3_PIN        27    // Relay 3 (Appliance)
#define LED_STATUS        2     // Built-in LED for status
#define BUZZER_PIN        26    // Alert buzzer (optional)

// ==================== GLOBAL OBJECTS ====================
DHT dht(DHT_PIN, DHT_TYPE);
WebServer server(80);

// ==================== SYSTEM STATE VARIABLES ====================
struct SystemState {
  float temperature;
  float humidity;
  bool motionDetected;
  bool relay1State;
  bool relay2State;
  bool relay3State;
  bool autoMode;
  unsigned long lastUpdate;
  unsigned long lastMotionTime;
  int errorCount;
} state;

// Safety thresholds
const float TEMP_MAX = 45.0;      // Maximum safe temperature (°C)
const float TEMP_MIN = -10.0;     // Minimum valid temperature
const float HUMIDITY_MAX = 95.0;  // Maximum humidity
const unsigned long WATCHDOG_TIMEOUT = 60000; // 1 minute watchdog

// ==================== FUNCTION PROTOTYPES ====================
void setupHardware();
void setupWiFi();
void setupWebServer();
void handleRoot();
void handleAPI();
void handleControl();
void handleNotFound();
void readSensors();
void controlRelays();
void checkSafety();
void autoModeLogic();
String getStatusJSON();
void blinkStatusLED(int times);

// ==================== SETUP ====================
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n\n========================================");
  Serial.println("ESP32 Smart Home Automation System");
  Serial.println("Version 1.0.0");
  Serial.println("========================================\n");
  
  // Initialize system state
  memset(&state, 0, sizeof(state));
  state.autoMode = false;
  state.lastUpdate = millis();
  
  // Hardware initialization
  setupHardware();
  
  // WiFi connection
  setupWiFi();
  
  // Web server
  setupWebServer();
  
  Serial.println("\n[SYSTEM] Initialization complete!");
  Serial.printf("[SYSTEM] Free heap: %d bytes\n", ESP.getFreeHeap());
  blinkStatusLED(3);
}

// ==================== MAIN LOOP ====================
void loop() {
  static unsigned long lastSensorRead = 0;
  static unsigned long lastWatchdog = millis();
  unsigned long currentTime = millis();
  
  // Handle web server requests
  server.handleClient();
  
  // Read sensors every 2 seconds
  if (currentTime - lastSensorRead >= 2000) {
    readSensors();
    lastSensorRead = currentTime;
  }
  
  // Auto mode logic
  if (state.autoMode) {
    autoModeLogic();
  }
  
  // Safety checks
  checkSafety();
  
  // Watchdog timer
  if (currentTime - lastWatchdog >= WATCHDOG_TIMEOUT) {
    if (state.errorCount > 5) {
      Serial.println("[ERROR] Too many errors, restarting...");
      delay(1000);
      ESP.restart();
    }
    lastWatchdog = currentTime;
  }
  
  // WiFi reconnect logic
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("[WARNING] WiFi disconnected, reconnecting...");
    setupWiFi();
  }
  
  delay(10); // Small delay to prevent watchdog issues
}

// ==================== HARDWARE SETUP ====================
void setupHardware() {
  Serial.println("[INIT] Configuring hardware...");
  
  // Configure pins
  pinMode(LED_STATUS, OUTPUT);
  pinMode(PIR_PIN, INPUT);
  pinMode(RELAY1_PIN, OUTPUT);
  pinMode(RELAY2_PIN, OUTPUT);
  pinMode(RELAY3_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  
  // Initialize relays to OFF (HIGH for active-low relays)
  digitalWrite(RELAY1_PIN, HIGH);
  digitalWrite(RELAY2_PIN, HIGH);
  digitalWrite(RELAY3_PIN, HIGH);
  digitalWrite(BUZZER_PIN, LOW);
  digitalWrite(LED_STATUS, LOW);
  
  // Initialize DHT sensor
  dht.begin();
  delay(2000); // DHT sensor stabilization time
  
  Serial.println("[INIT] Hardware configured successfully");
}

// ==================== WIFI SETUP ====================
void setupWiFi() {
  Serial.print("[WIFI] Connecting to ");
  Serial.println(WIFI_SSID);
  
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 30) {
    delay(500);
    Serial.print(".");
    digitalWrite(LED_STATUS, !digitalRead(LED_STATUS));
    attempts++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\n[WIFI] Connected!");
    Serial.print("[WIFI] IP Address: ");
    Serial.println(WiFi.localIP());
    Serial.print("[WIFI] Signal Strength: ");
    Serial.print(WiFi.RSSI());
    Serial.println(" dBm");
    digitalWrite(LED_STATUS, HIGH);
  } else {
    Serial.println("\n[ERROR] WiFi connection failed!");
    state.errorCount++;
  }
}

// ==================== WEB SERVER SETUP ====================
void setupWebServer() {
  Serial.println("[WEB] Starting web server...");
  
  server.on("/", handleRoot);
  server.on("/api/status", handleAPI);
  server.on("/api/control", HTTP_POST, handleControl);
  server.onNotFound(handleNotFound);
  
  server.begin();
  Serial.println("[WEB] Web server started on port 80");
}

// ==================== WEB HANDLERS ====================
void handleRoot() {
  String html = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>ESP32 Smart Home</title>
  <style>
    * { margin: 0; padding: 0; box-sizing: border-box; }
    body { font-family: Arial, sans-serif; background: linear-gradient(135deg, #667eea 0%, #764ba2 100%); color: #fff; padding: 20px; }
    .container { max-width: 800px; margin: 0 auto; }
    h1 { text-align: center; margin-bottom: 30px; font-size: 2em; }
    .card { background: rgba(255,255,255,0.1); backdrop-filter: blur(10px); border-radius: 15px; padding: 20px; margin-bottom: 20px; box-shadow: 0 8px 32px rgba(0,0,0,0.1); }
    .sensor-grid { display: grid; grid-template-columns: repeat(auto-fit, minmax(200px, 1fr)); gap: 15px; }
    .sensor-box { background: rgba(255,255,255,0.2); padding: 15px; border-radius: 10px; text-align: center; }
    .sensor-value { font-size: 2em; font-weight: bold; margin: 10px 0; }
    .control-grid { display: grid; grid-template-columns: repeat(auto-fit, minmax(150px, 1fr)); gap: 15px; }
    button { width: 100%; padding: 15px; font-size: 1em; border: none; border-radius: 8px; cursor: pointer; transition: all 0.3s; }
    button.on { background: #4CAF50; color: white; }
    button.off { background: #f44336; color: white; }
    button:hover { transform: translateY(-2px); box-shadow: 0 4px 12px rgba(0,0,0,0.2); }
    .status { display: inline-block; width: 12px; height: 12px; border-radius: 50%; margin-right: 8px; }
    .status.active { background: #4CAF50; box-shadow: 0 0 10px #4CAF50; }
    .status.inactive { background: #999; }
    .toggle { margin: 10px 0; }
    .footer { text-align: center; margin-top: 30px; opacity: 0.8; font-size: 0.9em; }
  </style>
</head>
<body>
  <div class="container">
    <h1>🏠 Smart Home Control</h1>
    
    <div class="card">
      <h2>📊 Sensor Readings</h2>
      <div class="sensor-grid">
        <div class="sensor-box">
          <div>🌡️ Temperature</div>
          <div class="sensor-value" id="temp">--</div>
          <div>°C</div>
        </div>
        <div class="sensor-box">
          <div>💧 Humidity</div>
          <div class="sensor-value" id="humidity">--</div>
          <div>%</div>
        </div>
        <div class="sensor-box">
          <div>🚶 Motion</div>
          <div class="sensor-value" id="motion">--</div>
        </div>
      </div>
    </div>
    
    <div class="card">
      <h2>🎛️ Device Control</h2>
      <div class="toggle">
        <label><input type="checkbox" id="autoMode"> Auto Mode</label>
      </div>
      <div class="control-grid">
        <button id="relay1" onclick="toggleRelay(1)">💡 Light</button>
        <button id="relay2" onclick="toggleRelay(2)">🌀 Fan</button>
        <button id="relay3" onclick="toggleRelay(3)">🔌 Outlet</button>
      </div>
    </div>
    
    <div class="footer">
      ESP32 Smart Home v1.0 | Last Update: <span id="lastUpdate">--</span>
    </div>
  </div>
  
  <script>
    function updateStatus() {
      fetch('/api/status')
        .then(res => res.json())
        .then(data => {
          document.getElementById('temp').textContent = data.temperature.toFixed(1);
          document.getElementById('humidity').textContent = data.humidity.toFixed(1);
          document.getElementById('motion').textContent = data.motion ? 'DETECTED' : 'Clear';
          document.getElementById('relay1').className = data.relay1 ? 'on' : 'off';
          document.getElementById('relay2').className = data.relay2 ? 'on' : 'off';
          document.getElementById('relay3').className = data.relay3 ? 'on' : 'off';
          document.getElementById('autoMode').checked = data.autoMode;
          document.getElementById('lastUpdate').textContent = new Date().toLocaleTimeString();
        })
        .catch(err => console.error('Error:', err));
    }
    
    function toggleRelay(relay) {
      fetch('/api/control', {
        method: 'POST',
        headers: {'Content-Type': 'application/x-www-form-urlencoded'},
        body: 'relay=' + relay + '&action=toggle'
      }).then(() => updateStatus());
    }
    
    document.getElementById('autoMode').addEventListener('change', function() {
      fetch('/api/control', {
        method: 'POST',
        headers: {'Content-Type': 'application/x-www-form-urlencoded'},
        body: 'autoMode=' + (this.checked ? '1' : '0')
      });
    });
    
    updateStatus();
    setInterval(updateStatus, 2000);
  </script>
</body>
</html>
)rawliteral";
  
  server.send(200, "text/html", html);
}

void handleAPI() {
  server.send(200, "application/json", getStatusJSON());
}

void handleControl() {
  if (server.hasArg("relay") && server.hasArg("action")) {
    int relay = server.arg("relay").toInt();
    String action = server.arg("action");
    
    bool *relayState = nullptr;
    int relayPin = 0;
    
    switch(relay) {
      case 1: relayState = &state.relay1State; relayPin = RELAY1_PIN; break;
      case 2: relayState = &state.relay2State; relayPin = RELAY2_PIN; break;
      case 3: relayState = &state.relay3State; relayPin = RELAY3_PIN; break;
    }
    
    if (relayState != nullptr) {
      if (action == "toggle") {
        *relayState = !(*relayState);
      } else if (action == "on") {
        *relayState = true;
      } else if (action == "off") {
        *relayState = false;
      }
      
      digitalWrite(relayPin, *relayState ? LOW : HIGH); // Active LOW relay
      Serial.printf("[CONTROL] Relay %d set to %s\n", relay, *relayState ? "ON" : "OFF");
    }
  }
  
  if (server.hasArg("autoMode")) {
    state.autoMode = server.arg("autoMode") == "1";
    Serial.printf("[CONTROL] Auto mode %s\n", state.autoMode ? "ENABLED" : "DISABLED");
  }
  
  server.send(200, "application/json", "{\"success\":true}");
}

void handleNotFound() {
  server.send(404, "text/plain", "404: Not Found");
}

// ==================== SENSOR READING ====================
void readSensors() {
  // Read DHT22 sensor
  float temp = dht.readTemperature();
  float humid = dht.readHumidity();
  
  // Validate readings
  if (!isnan(temp) && temp > TEMP_MIN && temp < TEMP_MAX) {
    state.temperature = temp;
  } else {
    Serial.println("[ERROR] Invalid temperature reading");
    state.errorCount++;
  }
  
  if (!isnan(humid) && humid > 0 && humid < HUMIDITY_MAX) {
    state.humidity = humid;
  } else {
    Serial.println("[ERROR] Invalid humidity reading");
    state.errorCount++;
  }
  
  // Read PIR sensor
  bool currentMotion = digitalRead(PIR_PIN);
  if (currentMotion && !state.motionDetected) {
    state.lastMotionTime = millis();
    Serial.println("[SENSOR] Motion detected!");
  }
  state.motionDetected = currentMotion;
  
  state.lastUpdate = millis();
  
  // Debug output every 10 seconds
  static unsigned long lastDebug = 0;
  if (millis() - lastDebug >= 10000) {
    Serial.printf("[SENSOR] T:%.1f°C H:%.1f%% M:%d\n", 
                  state.temperature, state.humidity, state.motionDetected);
    lastDebug = millis();
  }
}

// ==================== AUTO MODE LOGIC ====================
void autoModeLogic() {
  // Turn on light if motion detected
  if (state.motionDetected) {
    if (!state.relay1State) {
      state.relay1State = true;
      digitalWrite(RELAY1_PIN, LOW);
      Serial.println("[AUTO] Light turned ON (motion)");
    }
  } else {
    // Turn off light 30 seconds after last motion
    if (state.relay1State && (millis() - state.lastMotionTime > 30000)) {
      state.relay1State = false;
      digitalWrite(RELAY1_PIN, HIGH);
      Serial.println("[AUTO] Light turned OFF (no motion)");
    }
  }
  
  // Turn on fan if temperature exceeds threshold
  if (state.temperature > 28.0 && !state.relay2State) {
    state.relay2State = true;
    digitalWrite(RELAY2_PIN, LOW);
    Serial.println("[AUTO] Fan turned ON (high temp)");
  } else if (state.temperature < 25.0 && state.relay2State) {
    state.relay2State = false;
    digitalWrite(RELAY2_PIN, HIGH);
    Serial.println("[AUTO] Fan turned OFF (temp normal)");
  }
}

// ==================== SAFETY CHECKS ====================
void checkSafety() {
  // Temperature safety check
  if (state.temperature > TEMP_MAX) {
    Serial.println("[ALERT] Temperature critical! Shutting down relays...");
    digitalWrite(RELAY1_PIN, HIGH);
    digitalWrite(RELAY2_PIN, HIGH);
    digitalWrite(RELAY3_PIN, HIGH);
    state.relay1State = false;
    state.relay2State = false;
    state.relay3State = false;
    
    // Sound alarm
    tone(BUZZER_PIN, 1000, 500);
  }
  
  // Sensor timeout check
  if (millis() - state.lastUpdate > 10000) {
    Serial.println("[WARNING] Sensor timeout!");
    state.errorCount++;
  }
}

// ==================== UTILITY FUNCTIONS ====================
String getStatusJSON() {
  String json = "{";
  json += "\"temperature\":" + String(state.temperature, 1) + ",";
  json += "\"humidity\":" + String(state.humidity, 1) + ",";
  json += "\"motion\":" + String(state.motionDetected ? "true" : "false") + ",";
  json += "\"relay1\":" + String(state.relay1State ? "true" : "false") + ",";
  json += "\"relay2\":" + String(state.relay2State ? "true" : "false") + ",";
  json += "\"relay3\":" + String(state.relay3State ? "true" : "false") + ",";
  json += "\"autoMode\":" + String(state.autoMode ? "true" : "false") + ",";
  json += "\"uptime\":" + String(millis() / 1000) + ",";
  json += "\"freeHeap\":" + String(ESP.getFreeHeap()) + ",";
  json += "\"rssi\":" + String(WiFi.RSSI());
  json += "}";
  return json;
}

void blinkStatusLED(int times) {
  for (int i = 0; i < times; i++) {
    digitalWrite(LED_STATUS, HIGH);
    delay(100);
    digitalWrite(LED_STATUS, LOW);
    delay(100);
  }
}
