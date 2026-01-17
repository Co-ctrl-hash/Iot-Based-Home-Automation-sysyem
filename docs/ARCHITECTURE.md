# ESP32 Smart Home Automation - System Architecture

## 📐 Architecture Overview

This document explains the complete system architecture in simple engineering terms, perfect for understanding how all components work together.

---

## 🏗️ 1. HARDWARE ARCHITECTURE

### Block Diagram

```
┌─────────────────────────────────────────────────────────────────────┐
│                         HARDWARE LAYER                              │
└─────────────────────────────────────────────────────────────────────┘

┌──────────────┐         ┌─────────────────────────────┐         ┌──────────────┐
│   INPUT      │         │    PROCESSING UNIT          │         │   OUTPUT     │
│   DEVICES    │────────>│        ESP32-WROOM-32       │────────>│   DEVICES    │
│              │         │                             │         │              │
│              │         │  • Dual-core Xtensa @240MHz │         │              │
│              │         │  • 520 KB RAM, 4 MB Flash   │         │              │
│              │         │  • WiFi 802.11 b/g/n        │         │              │
└──────────────┘         │  • 34 GPIO pins             │         └──────────────┘
                         └─────────────────────────────┘
       │                              │                                   │
       │                              │                                   │
       ▼                              ▼                                   ▼

┌──────────────┐         ┌─────────────────────────────┐         ┌──────────────┐
│              │         │                             │         │              │
│  DHT22       │  GPIO15 │                             │ GPIO12  │  Relay 1     │
│  (Temp/Hum)  │────────>│                             │────────>│  (Light)     │
│              │         │                             │         │              │
│  • 1-wire    │         │                             │         │  • 10A@250V  │
│  • 0.5Hz     │         │      GPIO CONTROLLER        │         │  • Active-LOW│
│              │         │      & PERIPHERALS          │         │              │
├──────────────┤         │                             │         ├──────────────┤
│              │         │                             │         │              │
│  HC-SR501    │  GPIO13 │                             │ GPIO14  │  Relay 2     │
│  (PIR Motion)│────────>│                             │────────>│  (Fan)       │
│              │         │                             │         │              │
│  • Digital   │         │                             │         │  • 10A@250V  │
│  • 3-7m range│         │                             │         │  • Active-LOW│
│              │         │                             │         │              │
└──────────────┘         │                             │         ├──────────────┤
                         │                             │         │              │
                         │                             │ GPIO27  │  Relay 3     │
                         │                             │────────>│  (Appliance) │
┌──────────────┐         │                             │         │              │
│              │         │                             │         │  • 10A@250V  │
│  Power       │   5V    │                             │         │  • Active-LOW│
│  Supply      │────────>│                             │         │              │
│  5V @ 2A     │         │                             │         └──────────────┘
│              │  GND    │                             │
└──────────────┘────────>│                             │         ┌──────────────┐
                         │                             │ GPIO26  │              │
                         │                             │────────>│  Buzzer      │
┌──────────────┐         │                             │         │  (Alert)     │
│              │  WiFi   │                             │         │              │
│  Router      │<───────>│      WiFi TRANSCEIVER       │         └──────────────┘
│  (2.4 GHz)   │ 802.11n │                             │
│              │         │                             │         ┌──────────────┐
└──────────────┘         │                             │  GPIO2  │              │
                         │                             │────────>│  Status LED  │
                         │                             │         │  (Built-in)  │
                         └─────────────────────────────┘         └──────────────┘
```

### Hardware Component Details

#### 1. **Processing Unit: ESP32**
   - **Role:** Central brain of the system
   - **Function:** 
     - Reads sensor data via GPIO
     - Processes logic (auto mode, safety checks)
     - Controls relay outputs
     - Manages WiFi communication
     - Hosts web server
   
   - **Key Specifications:**
     - CPU: Dual-core Tensilica Xtensa LX6 @ 240 MHz
     - RAM: 520 KB SRAM (for program execution)
     - Flash: 4 MB (for program storage)
     - WiFi: Built-in 2.4 GHz transceiver
     - ADC: 12-bit, 18 channels (not used here)
     - GPIO: 34 pins (we use 6)

#### 2. **Input Devices**

   **A. DHT22 Temperature & Humidity Sensor**
   - **Interface:** Single-wire digital (custom protocol)
   - **Connection:** GPIO15
   - **Pull-up:** 10kΩ resistor to 3.3V (required for open-drain output)
   - **Power:** 3.3V @ 1.5 mA
   - **Data Rate:** 0.5 Hz (one reading every 2 seconds max)
   - **Output:** 40-bit digital data (16-bit temp + 16-bit humidity + 8-bit checksum)
   
   **Communication Protocol:**
   ```
   ESP32 pulls LOW (1-10ms) → Release → DHT responds → 40 bits data
   Each bit: 50µs LOW + (26-28µs HIGH = 0, 70µs HIGH = 1)
   ```

   **B. HC-SR501 PIR Motion Sensor**
   - **Interface:** Digital GPIO
   - **Connection:** GPIO13
   - **Power:** 5V @ 50 µA (idle), 35 mA (active)
   - **Output:** 3.3V when motion detected, 0V when clear
   - **Detection:** Passive infrared (senses body heat movement)
   - **Range:** 3-7 meters (adjustable)

#### 3. **Output Devices**

   **A. Relay Module (4-Channel, using 3)**
   - **Interface:** Digital GPIO (active-LOW)
   - **Connections:** GPIO12, GPIO14, GPIO27
   - **Power:** 5V @ 15 mA per relay (coil)
   - **Contact Rating:** 10A @ 250VAC or 30VDC
   - **Isolation:** Optocoupler between ESP32 and relay coil
   
   **Active-LOW Logic:**
   ```
   GPIO = LOW  (0V)   → Relay ON  (contacts closed)
   GPIO = HIGH (3.3V) → Relay OFF (contacts open)
   ```
   
   **Why Active-LOW?**
   - Safety: If ESP32 crashes/resets, GPIOs default to HIGH → Relays OFF
   - Default state on power-up: Relays remain OFF until explicitly turned ON

   **B. Buzzer (Optional Alert)**
   - **Interface:** Digital GPIO
   - **Connection:** GPIO26
   - **Function:** Audio alerts for critical conditions

   **C. Status LED**
   - **Interface:** Built-in LED on GPIO2
   - **Function:** System status indication (WiFi connected, errors, etc.)

#### 4. **Power System**
   - **Input:** 5V DC @ 2A (wall adapter)
   - **Distribution:**
     - ESP32 VIN: 5V (internal regulator → 3.3V for logic)
     - DHT22: 3.3V (low power)
     - PIR Sensor: 5V (needs higher voltage)
     - Relay Module: 5V (coil drive)
   - **Current Budget:**
     - ESP32: ~160 mA (WiFi active)
     - Sensors: ~40 mA
     - Relays: ~45 mA (coils only, not load)
     - **Total: ~250 mA** (well within 2A supply)

---

## 💾 2. SOFTWARE ARCHITECTURE

### Layered Architecture

```
┌─────────────────────────────────────────────────────────────────┐
│                    PRESENTATION LAYER                           │
│  ┌─────────────────────────────────────────────────────────┐   │
│  │  Web Browser (User Interface)                           │   │
│  │  • HTML5 + CSS3 (Responsive Design)                     │   │
│  │  • JavaScript (AJAX for real-time updates)              │   │
│  │  • Auto-refresh every 2 seconds                         │   │
│  └─────────────────────────────────────────────────────────┘   │
└────────────────────────────┬────────────────────────────────────┘
                             │ HTTP Request/Response
                             ▼
┌─────────────────────────────────────────────────────────────────┐
│                    APPLICATION LAYER                            │
│  ┌─────────────────────────────────────────────────────────┐   │
│  │  Web Server (Port 80)                                   │   │
│  │  • Handles HTTP requests                                │   │
│  │  • Routes: /, /api/status, /api/control                │   │
│  │  • Serves HTML pages                                    │   │
│  │  • Returns JSON data                                    │   │
│  │  • Processes control commands                           │   │
│  └─────────────────────────────────────────────────────────┘   │
└────────────────────────────┬────────────────────────────────────┘
                             │ Function Calls
                             ▼
┌─────────────────────────────────────────────────────────────────┐
│                    BUSINESS LOGIC LAYER                         │
│  ┌──────────────┐  ┌──────────────┐  ┌──────────────┐         │
│  │ Auto Mode    │  │ Safety       │  │ State        │         │
│  │ Logic        │  │ Manager      │  │ Manager      │         │
│  ├──────────────┤  ├──────────────┤  ├──────────────┤         │
│  │• Motion→Light│  │• Temp limits │  │• System vars │         │
│  │• Temp→Fan    │  │• Watchdog    │  │• Device state│         │
│  │• Hysteresis  │  │• Error count │  │• Timestamps  │         │
│  └──────────────┘  └──────────────┘  └──────────────┘         │
└────────────────────────────┬────────────────────────────────────┘
                             │ API Calls
                             ▼
┌─────────────────────────────────────────────────────────────────┐
│                    HARDWARE ABSTRACTION LAYER                   │
│  ┌──────────────┐  ┌──────────────┐  ┌──────────────┐         │
│  │ Sensor       │  │ Actuator     │  │ WiFi         │         │
│  │ Interface    │  │ Interface    │  │ Interface    │         │
│  ├──────────────┤  ├──────────────┤  ├──────────────┤         │
│  │• readSensors │  │• controlRelay│  │• connect     │         │
│  │• DHT22 lib   │  │• digitalWrite│  │• getStatus   │         │
│  │• PIR read    │  │• PWM control │  │• reconnect   │         │
│  └──────────────┘  └──────────────┘  └──────────────┘         │
└────────────────────────────┬────────────────────────────────────┘
                             │ Register Access
                             ▼
┌─────────────────────────────────────────────────────────────────┐
│                    HARDWARE LAYER (ESP32)                       │
│  ┌──────────────┐  ┌──────────────┐  ┌──────────────┐         │
│  │ GPIO Driver  │  │ WiFi Driver  │  │ Timer Driver │         │
│  │              │  │              │  │              │         │
│  │• Pin control │  │• TCP/IP stack│  │• millis()    │         │
│  │• Interrupts  │  │• MAC layer   │  │• delay()     │         │
│  └──────────────┘  └──────────────┘  └──────────────┘         │
└─────────────────────────────────────────────────────────────────┘
```

### Software Components Explained

#### 1. **Main Loop Architecture**
```cpp
void loop() {
    // Non-blocking event-driven architecture
    
    server.handleClient();          // Process web requests (10ms)
    
    if (time_for_sensor_read) {
        readSensors();              // Read DHT22, PIR (100ms)
    }
    
    if (autoMode) {
        autoModeLogic();            // Check conditions, control relays (5ms)
    }
    
    checkSafety();                  // Validate system state (2ms)
    
    if (watchdog_timeout) {
        checkErrors();              // Count errors, restart if needed
    }
    
    if (!WiFi.connected()) {
        reconnectWiFi();            // Attempt reconnection
    }
    
    delay(10);                      // Small delay to prevent WDT reset
}
```

**Key Concept: Non-Blocking Design**
- Never use long `delay()` calls (blocks everything)
- Use `millis()` for timing (counts milliseconds since boot)
- Example:
  ```cpp
  static unsigned long lastRead = 0;
  if (millis() - lastRead >= 2000) {  // 2 seconds elapsed?
      readSensors();
      lastRead = millis();
  }
  ```

#### 2. **State Management**
```cpp
struct SystemState {
    // Sensor values
    float temperature;           // °C
    float humidity;              // %
    bool motionDetected;         // true/false
    
    // Actuator states
    bool relay1State;            // Light
    bool relay2State;            // Fan
    bool relay3State;            // Appliance
    
    // System state
    bool autoMode;               // Auto control enabled?
    unsigned long lastUpdate;    // Timestamp
    unsigned long lastMotionTime;// Last motion detected
    int errorCount;              // Accumulated errors
};
```

**Why use a struct?**
- Groups related data together
- Easy to pass to functions
- Clear system state snapshot
- Simple to debug (print entire struct)

#### 3. **Auto Mode Logic Flow**
```
START Auto Mode
     │
     ▼
┌────────────────┐
│ Read Motion    │
│ Sensor (PIR)   │
└────┬───────────┘
     │
     ▼
  Motion
 Detected?
     │
   ┌─┴─┐
   │YES│───────> Turn Light ON ──┐
   └───┘                          │
     │                            │
   ┌─┴─┐                          │
   │NO │                          │
   └─┬─┘                          │
     │                            │
     ▼                            │
  >30 sec                         │
  since last                      │
  motion?                         │
     │                            │
   ┌─┴─┐                          │
   │YES│───────> Turn Light OFF   │
   └───┘                          │
     │                            │
     │<───────────────────────────┘
     │
     ▼
┌────────────────┐
│ Read Temp      │
│ Sensor (DHT22) │
└────┬───────────┘
     │
     ▼
  Temp > 28°C?
     │
   ┌─┴─┐
   │YES│───────> Turn Fan ON
   └───┘
     │
   ┌─┴─┐
   │NO │
   └─┬─┘
     │
     ▼
  Temp < 25°C?
     │
   ┌─┴─┐
   │YES│───────> Turn Fan OFF
   └───┘
     │
     └────────> CONTINUE LOOP
```

**Hysteresis Explanation:**
- Fan turns ON at 28°C
- Fan turns OFF at 25°C
- **3°C gap prevents rapid toggling** (called hysteresis)
- Without hysteresis: 27.5°C → ON, 27.4°C → OFF, 27.5°C → ON... (relay wear)

#### 4. **Safety Manager**
```
Safety Check Cycle (Every Loop)
     │
     ▼
┌──────────────────┐
│ Check Temperature│  ──> > 45°C? ──YES──> EMERGENCY SHUTDOWN
└────┬─────────────┘                      • All relays OFF
     │NO                                  • Sound buzzer
     │                                    • Log error
     ▼
┌──────────────────┐
│ Check Sensor     │  ──> Timeout? ─YES──> Increment error
│ Timeout          │                       count
└────┬─────────────┘
     │NO
     ▼
┌──────────────────┐
│ Check Error      │  ──> >5 errors?─YES──> RESTART ESP32
│ Count            │
└────┬─────────────┘
     │NO
     ▼
   System OK, Continue
```

---

## 📊 3. DATA FLOW ARCHITECTURE

### Sensor to Display Flow

```
┌─────────────┐
│   DHT22     │  Step 1: Physical Measurement
│  (Sensor)   │  • Thermistor measures temperature
└──────┬──────┘  • Capacitive sensor measures humidity
       │
       ▼ (Single-wire protocol)
┌─────────────┐
│   ESP32     │  Step 2: Data Acquisition
│  GPIO15     │  • Send start signal (LOW for 10ms)
│  (Input)    │  • Read 40 bits (temp + humidity + checksum)
└──────┬──────┘  • Parse bits into integer values
       │
       ▼ (Function call: dht.readTemperature())
┌─────────────┐
│ readSensors │  Step 3: Data Processing
│  Function   │  • Convert to float (e.g., 245 → 24.5°C)
│             │  • Validate range (-10°C to 45°C)
└──────┬──────┘  • Check for NaN (Not a Number)
       │
       ▼ (Store in struct)
┌─────────────┐
│ SystemState │  Step 4: State Storage
│   .temp     │  • state.temperature = 24.5
│  .humidity  │  • state.humidity = 55.0
└──────┬──────┘  • state.lastUpdate = millis()
       │
       ▼ (Trigger: Web request /api/status)
┌─────────────┐
│ getStatusJSON│ Step 5: Serialization
│  Function   │  • Create JSON string
│             │  • {"temperature": 24.5, "humidity": 55.0}
└──────┬──────┘
       │
       ▼ (HTTP Response)
┌─────────────┐
│ Web Server  │  Step 6: Transmission
│  (ESP32)    │  • Send HTTP 200 OK
│             │  • Content-Type: application/json
└──────┬──────┘  • Body: JSON data
       │
       ▼ (WiFi → Router → Device)
┌─────────────┐
│  Browser    │  Step 7: Rendering
│ JavaScript  │  • Parse JSON response
│             │  • Update HTML elements
│             │  • document.getElementById('temp').text = 24.5
└─────────────┘  • Repeat every 2 seconds
```

### Control Flow (User → Actuator)

```
┌─────────────┐
│   User      │  Step 1: User Action
│  (Browser)  │  • Clicks "Light ON" button
└──────┬──────┘  • JavaScript captures click
       │
       ▼ (AJAX POST request)
┌─────────────┐
│   HTTP      │  Step 2: Network Transmission
│  Request    │  • POST /api/control
│             │  • Body: "relay=1&action=on"
└──────┬──────┘  • WiFi → Router → ESP32
       │
       ▼ (Web server processes)
┌─────────────┐
│ handleControl| Step 3: Request Parsing
│  Function   │  • server.arg("relay") → "1"
│             │  • server.arg("action") → "on"
└──────┬──────┘  • Identify target: Relay 1 (GPIO12)
       │
       ▼ (Validate and execute)
┌─────────────┐
│ Business    │  Step 4: State Update
│ Logic       │  • state.relay1State = true
│             │  • Log: "[CONTROL] Relay 1 ON"
└──────┬──────┘
       │
       ▼ (Hardware command)
┌─────────────┐
│ digitalWrite│  Step 5: GPIO Control
│  (GPIO12)   │  • Set GPIO12 to LOW (active-LOW relay)
│             │  • CPU writes to GPIO register
└──────┬──────┘  • Physical voltage: 3.3V → 0V
       │
       ▼ (Electrical signal)
┌─────────────┐
│ Relay Coil  │  Step 6: Relay Actuation
│             │  • Current flows through coil
│             │  • Electromagnetic field pulls contact
└──────┬──────┘  • Audible "click" sound
       │
       ▼ (Contacts close)
┌─────────────┐
│  Light      │  Step 7: Load Activation
│ (Connected  │  • COM-NO contacts closed
│  Device)    │  • Circuit completes
└─────────────┘  • Light turns ON
```

---

## 🌐 4. COMMUNICATION ARCHITECTURE

### Network Topology

```
                    Internet (Optional)
                           │
                           ▼
                  ┌─────────────────┐
                  │   WiFi Router   │
                  │   (2.4 GHz)     │
                  │                 │
                  │  DHCP Server    │
                  │  IP: 192.168.1.1│
                  └────────┬────────┘
                           │
          ┌────────────────┼────────────────┐
          │                │                │
          ▼                ▼                ▼
  ┌───────────────┐ ┌───────────────┐ ┌───────────────┐
  │   ESP32       │ │   Laptop      │ │  Smartphone   │
  │               │ │               │ │               │
  │ IP: 192.168   │ │ IP: 192.168   │ │ IP: 192.168   │
  │     .1.100    │ │     .1.50     │ │     .1.75     │
  │               │ │               │ │               │
  │ MAC: xx:xx:.. │ │ Browser       │ │ Browser       │
  └───────────────┘ └───────────────┘ └───────────────┘
```

### WiFi Connection Process

```
ESP32 Boot
   │
   ▼
┌──────────────────┐
│ Initialize WiFi  │  WiFi.mode(WIFI_STA)
│ Station Mode     │  (Client mode, not Access Point)
└────┬─────────────┘
     │
     ▼
┌──────────────────┐
│ Begin Connection │  WiFi.begin(SSID, PASSWORD)
│ to Router        │  • Send association request
└────┬─────────────┘  • Include credentials
     │
     ▼
┌──────────────────┐
│ Wait for         │  Loop: while(status != CONNECTED)
│ Connection       │  • Timeout: 30 attempts × 500ms = 15 sec
└────┬─────────────┘  • Blink LED during connection
     │
     ▼
  Connected?
     │
   ┌─┴─┐
   │YES│──────────────┐
   └───┘              │
     │                │
   ┌─┴─┐              │
   │NO │              │
   └─┬─┘              │
     │                │
     ▼                │
 Increment            │
 error count          │
 Return failure       │
     │                │
     │<───────────────┘
     │
     ▼
┌──────────────────┐
│ DHCP Request     │  Router assigns IP address
│                  │  • Request: "I need an IP"
└────┬─────────────┘  • Response: "Use 192.168.1.100"
     │
     ▼
┌──────────────────┐
│ Connection OK    │  WiFi.localIP() returns assigned IP
│ Start Services   │  • Print IP to serial
└────┬─────────────┘  • Start web server
     │                • LED solid ON
     ▼
   READY
```

### HTTP Communication Protocol

#### **GET Request Example: /api/status**

```
CLIENT (Browser)                      SERVER (ESP32)
      │                                     │
      │  ──────── TCP Connect ──────────>  │
      │           (Port 80)                 │
      │                                     │
      │  ──────── HTTP Request ─────────>  │
      │  GET /api/status HTTP/1.1           │
      │  Host: 192.168.1.100                │
      │  Accept: application/json           │
      │  Connection: keep-alive             │
      │                                     │
      │                                     │ [ESP32 processes]
      │                                     │ • Call handleAPI()
      │                                     │ • Read state struct
      │                                     │ • Build JSON string
      │                                     │
      │  <──────── HTTP Response ────────  │
      │  HTTP/1.1 200 OK                    │
      │  Content-Type: application/json     │
      │  Content-Length: 156                │
      │  Connection: keep-alive             │
      │                                     │
      │  {                                  │
      │    "temperature": 24.5,             │
      │    "humidity": 55.0,                │
      │    "motion": false,                 │
      │    "relay1": true,                  │
      │    "relay2": false,                 │
      │    "relay3": false,                 │
      │    "autoMode": true                 │
      │  }                                  │
      │                                     │
      │  [Browser JavaScript processes]    │
      │  • Parse JSON                       │
      │  • Update DOM elements              │
      │                                     │
```

#### **POST Request Example: /api/control**

```
CLIENT (Browser)                      SERVER (ESP32)
      │                                     │
      │  ──────── HTTP Request ─────────>  │
      │  POST /api/control HTTP/1.1         │
      │  Host: 192.168.1.100                │
      │  Content-Type: application/x-www-form-urlencoded
      │  Content-Length: 18                 │
      │                                     │
      │  relay=1&action=on                  │
      │                                     │
      │                                     │ [ESP32 processes]
      │                                     │ • Call handleControl()
      │                                     │ • Parse form data
      │                                     │ • Validate relay number
      │                                     │ • Update state.relay1State
      │                                     │ • Call digitalWrite()
      │                                     │ • Physical relay clicks
      │                                     │
      │  <──────── HTTP Response ────────  │
      │  HTTP/1.1 200 OK                    │
      │  Content-Type: application/json     │
      │                                     │
      │  {"success": true}                  │
      │                                     │
```

### Protocol Stack (OSI Model)

```
┌─────────────────────────────────────────────────────────┐
│ Layer 7: APPLICATION                                    │
│ • HTTP (Web Server)                                     │
│ • JSON (Data Format)                                    │
│ • HTML/CSS/JavaScript (UI)                              │
└────────────────────┬────────────────────────────────────┘
                     │
┌────────────────────▼────────────────────────────────────┐
│ Layer 4: TRANSPORT                                      │
│ • TCP (Transmission Control Protocol)                   │
│ • Port 80 (HTTP Server)                                 │
│ • Reliable, ordered delivery                            │
└────────────────────┬────────────────────────────────────┘
                     │
┌────────────────────▼────────────────────────────────────┐
│ Layer 3: NETWORK                                        │
│ • IP (Internet Protocol)                                │
│ • IPv4: 192.168.1.100 (ESP32 address)                   │
│ • Routing between devices                               │
└────────────────────┬────────────────────────────────────┘
                     │
┌────────────────────▼────────────────────────────────────┐
│ Layer 2: DATA LINK                                      │
│ • WiFi MAC (Medium Access Control)                      │
│ • MAC Address: Unique device identifier                 │
│ • Frame formatting                                      │
└────────────────────┬────────────────────────────────────┘
                     │
┌────────────────────▼────────────────────────────────────┐
│ Layer 1: PHYSICAL                                       │
│ • WiFi Radio (2.4 GHz)                                  │
│ • IEEE 802.11 b/g/n                                     │
│ • Modulation: OFDM (Orthogonal Frequency Division)     │
│ • Electromagnetic waves                                 │
└─────────────────────────────────────────────────────────┘
```

---

## ⚡ 5. TIMING AND PERFORMANCE

### System Timing Diagram

```
Time (ms)    0        2000      4000      6000      8000      10000
             │          │         │         │         │          │
─────────────┼──────────┼─────────┼─────────┼─────────┼──────────┼──>
             │          │         │         │         │          │
Main Loop: ──┤█┤█┤█┤█┤█──┤█┤█┤█┤█──┤█┤█┤█┤█──┤█┤█┤█┤█──┤█┤█┤█┤█──┤  (~10ms cycle)
             │          │         │         │         │          │
Sensor Read: ─────────█──────────█──────────█──────────█──────────█  (Every 2000ms)
             │          │         │         │         │          │
Web Request: ──█────█───────█────────█──────────────█──────█───────  (Random, client-driven)
             │          │         │         │         │          │
Auto Mode:   █─█─█─█─█─█──█─█─█─█─█──█─█─█─█─█──█─█─█─█─█──█─█─█─█  (Every loop)
             │          │         │         │         │          │
Safety Check:█─█─█─█─█─█──█─█─█─█─█──█─█─█─█─█──█─█─█─█─█──█─█─█─█  (Every loop)
             │          │         │         │         │          │
Watchdog:    ──────────────────────────────────────────────█───────  (Every 60000ms)
             │          │         │         │         │          │

Legend:
  █ = Task executing
  ─ = Idle or waiting
```

### Execution Time Budget

| Task | Frequency | Duration | CPU % |
|------|-----------|----------|-------|
| Main loop overhead | ~100 Hz | 1 ms | 10% |
| Sensor reading (DHT22) | 0.5 Hz | 100 ms | 5% |
| Web server handling | Variable | 5-50 ms | <5% |
| Auto mode logic | ~100 Hz | 0.5 ms | 5% |
| Safety checks | ~100 Hz | 0.2 ms | 2% |
| WiFi stack | Async | Variable | 5-10% |
| **Total** | | | **~32%** |

**Remaining 68% CPU:** Available for extensions, idle power saving

---

## 🔄 6. STATE MACHINE DIAGRAM

```
┌─────────────────────────────────────────────────────────────┐
│                     SYSTEM STATE MACHINE                    │
└─────────────────────────────────────────────────────────────┘

       POWER ON
           │
           ▼
    ┌──────────────┐
    │ INITIALIZING │  • Configure GPIO
    │              │  • Start DHT22
    └──────┬───────┘  • Initialize variables
           │
           ▼
    ┌──────────────┐
    │  CONNECTING  │  • Attempt WiFi connection
    │   TO WIFI    │  • Timeout: 30 attempts
    └──────┬───────┘
           │
      ┌────┴────┐
      │ Success?│
      └────┬────┘
           │
     ┌─────┴─────┐
   YES│         NO│
     ▼             ▼
┌──────────┐  ┌──────────────┐
│ CONNECTED│  │WIFI_FAILED   │───┐
│          │  │ Retry in 30s │   │ (Increment error)
└────┬─────┘  └──────────────┘   │
     │                            │
     │<───────────────────────────┘
     │
     ▼
┌──────────────┐
│ STARTING     │  • Start web server
│ SERVICES     │  • Initialize sensors
└──────┬───────┘  • Set default states
       │
       ▼
┌──────────────┐
│   READY      │<────────────────┐
│  (RUNNING)   │                 │
│              │                 │
│ • Read sensors every 2s        │
│ • Handle web requests          │
│ • Execute auto mode            │
│ • Safety checks                │
└──────┬───────┘                 │
       │                         │
       │ (Normal operation)      │
       │                         │
       │     ┌──────────────┐    │
       ├────>│ AUTO MODE    │────┤
       │     │  ENABLED     │    │
       │     └──────────────┘    │
       │                         │
       │     ┌──────────────┐    │
       ├────>│ MANUAL MODE  │────┤
       │     │ (User Control)   │
       │     └──────────────┘    │
       │                         │
       │ (Critical condition)    │
       ▼                         │
┌──────────────┐                 │
│  EMERGENCY   │                 │
│   SHUTDOWN   │                 │
│              │                 │
│ • Temp > 45°C                  │
│ • All relays OFF               │
│ • Buzzer ON                    │
└──────┬───────┘                 │
       │                         │
       │ (Condition cleared)     │
       └─────────────────────────┘
       │
       │ (Error count > 5)
       ▼
┌──────────────┐
│   RESTART    │  ESP.restart()
│              │  • Save critical data (if needed)
└──────┬───────┘  • Clear error counter
       │          • Reboot system
       │
       └──────────> POWER ON (restart loop)
```

---

## 📈 7. SCALABILITY AND FUTURE ARCHITECTURE

### Current vs. Scaled Architecture

**Current System (1 Device):**
```
Browser <──> ESP32 (Direct HTTP)
```

**Scaled System (100+ Devices):**
```
                 ┌─────────────────┐
                 │  Cloud Platform │
                 │  (AWS IoT Core) │
                 └────────┬────────┘
                          │
                  ┌───────▼────────┐
                  │  MQTT Broker   │
                  │  (Message Hub) │
                  └───────┬────────┘
                          │
        ┌─────────────────┼─────────────────┐
        │                 │                 │
        ▼                 ▼                 ▼
   ┌────────┐        ┌────────┐       ┌────────┐
   │ ESP32  │        │ ESP32  │  ...  │ ESP32  │
   │   #1   │        │   #2   │       │  #100  │
   └────────┘        └────────┘       └────────┘
        │                 │                 │
        ▼                 ▼                 ▼
   [Sensors]         [Sensors]         [Sensors]
   [Relays]          [Relays]          [Relays]

   Dashboard (Web/Mobile) <──> Cloud API <──> MQTT
```

---

## 🎓 KEY CONCEPTS FOR ECE STUDENTS

### 1. **Embedded Systems Fundamentals**
   - **Microcontroller vs. Microprocessor:** MCU includes RAM, Flash, and peripherals on-chip
   - **Real-time operation:** Meeting timing deadlines (sensor reads every 2s)
   - **Resource constraints:** Limited RAM (520KB), must be memory-efficient

### 2. **Digital I/O**
   - **GPIO:** General Purpose Input/Output pins
   - **Logic levels:** HIGH (3.3V) vs LOW (0V)
   - **Pull-up/Pull-down resistors:** Prevent floating inputs
   - **Active-LOW vs Active-HIGH:** Control relay logic

### 3. **Communication Protocols**
   - **Single-wire (DHT22):** Custom timing-based protocol
   - **WiFi (802.11n):** Wireless networking at 2.4GHz
   - **HTTP:** Application-layer protocol for web communication
   - **TCP/IP Stack:** Layered network architecture

### 4. **Software Architecture**
   - **State machine:** Discrete states with transitions
   - **Event-driven programming:** React to inputs (button press, timer)
   - **Non-blocking code:** Don't halt execution waiting for events
   - **Interrupt vs. Polling:** This project uses polling (simpler)

### 5. **Safety-Critical Design**
   - **Watchdog timer:** Automatic recovery from hangs
   - **Input validation:** Reject out-of-range data
   - **Fail-safe defaults:** Relays OFF on power-up/crash
   - **Error handling:** Graceful degradation, not catastrophic failure

### 6. **Power Management**
   - **Current budget:** Sum all component currents
   - **Voltage regulation:** 5V input → 3.3V logic (internal LDO)
   - **Power supply sizing:** 2A supply for 250mA load (headroom)

---

## 📚 SUMMARY TABLE

| Aspect | Technology/Method | Reason |
|--------|-------------------|--------|
| **MCU** | ESP32 | Built-in WiFi, dual-core, low cost |
| **Sensors** | DHT22, HC-SR501 | Reliable, widely available, simple interface |
| **Actuators** | Relay module | Isolates high voltage, standard interface |
| **Communication** | HTTP over WiFi | Simple, widely supported, no external server |
| **Architecture** | Layered (HAL, Logic, Presentation) | Modular, maintainable, testable |
| **Control** | Event-driven loop | Non-blocking, responsive |
| **Safety** | Watchdog + validation | Prevents hangs and dangerous states |
| **UI** | Web-based | No app install, cross-platform |
| **Data Format** | JSON | Human-readable, widely supported |
| **Power** | 5V DC | Common voltage, safe for prototyping |

---

## 🔍 INTERVIEW TALKING POINTS

1. **"Explain your system architecture in 2 minutes"**
   - Three layers: Hardware (sensors/relays) → Firmware (ESP32 logic) → Interface (web UI)
   - Non-blocking event-driven control loop
   - HTTP-based communication for simplicity
   - Safety mechanisms throughout (watchdog, validation, fail-safe)

2. **"Why use HTTP instead of MQTT?"**
   - HTTP: Simple, no broker needed, direct control, good for single device
   - MQTT: Better for many devices, publish-subscribe, lower bandwidth
   - For this prototype, HTTP sufficient; MQTT for scaling to 100+ devices

3. **"How does auto mode work?"**
   - Logic runs every main loop cycle (~10ms)
   - Checks conditions: motion detected? temp > threshold?
   - Takes action: turn relay ON/OFF via digitalWrite()
   - Hysteresis prevents rapid toggling (28°C ON, 25°C OFF)

4. **"What's the biggest challenge?"**
   - **Timing:** Balancing sensor reads (slow), web server (variable), and control (fast)
   - **Solution:** Non-blocking design with millis() timing
   - **Safety:** Ensuring relays don't stay ON during fault
   - **Solution:** Active-LOW logic + watchdog timer

---

**This architecture demonstrates understanding of:**
✅ Hardware-software integration  
✅ Network communication  
✅ Real-time embedded systems  
✅ Safety-critical design  
✅ Modular software architecture  

Perfect for demonstrating comprehensive embedded systems knowledge in interviews!
