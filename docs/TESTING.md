# ESP32 IoT Smart Home - Testing & Validation Plan

**Document Version:** 1.0  
**Date:** January 17, 2026  
**Project:** Simple Smart Home (2 Relays + DHT11)

---

## Table of Contents

1. [Testing Overview](#testing-overview)
2. [Test Environment Setup](#test-environment-setup)
3. [Functional Testing](#functional-testing)
4. [Reliability Testing](#reliability-testing)
5. [Stress Testing](#stress-testing)
6. [Data Validation](#data-validation)
7. [Test Results Template](#test-results-template)
8. [Common Failure Modes](#common-failure-modes)

---

## Testing Overview

### Testing Philosophy

**Goal:** Ensure the ESP32 smart home system operates reliably for **30+ days** without intervention, handling real-world failure scenarios gracefully.

### Test Pyramid Structure

```
                    /\
                   /  \          System/Integration Tests (10%)
                  /    \         - End-to-end scenarios
                 /------\        - 24-hour burn-in
                /        \       
               /  Stress  \      Stress Tests (20%)
              /   Tests    \     - WiFi failures
             /              \    - Sensor failures
            /----------------\   - High request rate
           /                  \  
          /  Reliability Tests \  Reliability Tests (30%)
         /                      \ - Power cycle recovery
        /------------------------\ - Long-duration stability
       /                          \
      /    Functional Tests        \ Functional Tests (40%)
     /                              \ - Unit tests per component
    /________________________________\ - Feature validation
```

**Why this matters:** Most failures happen at integration points (WiFi + Sensor + Relay coordination), not individual components.

---

## Test Environment Setup

### Hardware Requirements

1. **ESP32 Development Board** (target device)
2. **2-Channel Relay Module** with LEDs
3. **DHT11 Temperature Sensor** with 10kΩ pull-up resistor
4. **USB Power Supply** (5V, 2A minimum)
5. **WiFi Router** (2.4GHz network)
6. **Mobile Device** (iOS/Android with browser)
7. **Multimeter** (for voltage/current measurements)
8. **Heat Source** (hair dryer for temperature testing)

### Software Tools

- **Arduino IDE** (serial monitor for logging)
- **Postman/cURL** (API testing)
- **WiFi Analyzer App** (signal strength monitoring)
- **Spreadsheet** (test results tracking)

### Safety Checklist

- [ ] All AC wiring is disconnected (use DC loads only for testing)
- [ ] Relay module has proper isolation
- [ ] Power supply is rated for continuous operation
- [ ] Fire extinguisher is accessible
- [ ] Room has ventilation (for thermal tests)

---

## Functional Testing

### FT-1: Power-On Self-Test (POST)

**Objective:** Verify all components initialize correctly at startup.

**Procedure:**

1. Connect ESP32 to power
2. Open Serial Monitor (115200 baud)
3. Observe boot sequence

**Expected Output:**

```
========================================
ESP32 Smart Home System Starting...
========================================

[INIT] Configuring GPIO pins...
[INIT] GPIO configured - All relays OFF
[INIT] Starting DHT11 sensor...
[INIT] DHT11 ready
[WiFi] Connecting to WiFi...
[WiFi] Connected successfully!
[WiFi] IP Address: 192.168.1.100
[INIT] Setting up web server...
[INIT] Web server started on port 80

========================================
System Initialization Complete!
========================================
```

**Pass Criteria:**

- ✅ All initialization steps complete
- ✅ WiFi connects within 15 seconds
- ✅ IP address displayed
- ✅ Status LED blinks 3 times
- ✅ Relay LEDs are OFF (fail-safe state)

**Failure Mode Coverage:**

- **WiFi credential error** → System reports failure, continues operating
- **DHT11 not connected** → Sensor shows 0°C, system remains stable
- **Relay module unpowered** → No crash, GPIO configured correctly

**How This Improves Reliability:**  
Ensures fail-safe defaults (relays OFF) are applied even if components fail. System never starts in an unsafe state.

---

### FT-2: Relay Control via Web Interface

**Objective:** Verify relay control through mobile browser.

**Test Matrix:**

| Test Case | Action | Relay 1 Expected | Relay 2 Expected | Verification Method |
|-----------|--------|------------------|------------------|---------------------|
| FT-2.1 | Open web interface | OFF | OFF | Visual (relay LED OFF) |
| FT-2.2 | Click "Light ON" | ON | OFF | Visual + Serial: `[CONTROL] Relay 1 now: ON` |
| FT-2.3 | Click "Fan ON" | ON | ON | Visual (both LEDs ON) |
| FT-2.4 | Click "Light OFF" | OFF | ON | Visual + Serial |
| FT-2.5 | Refresh browser | OFF | ON | State persists after refresh |
| FT-2.6 | Click "Fan OFF" | OFF | OFF | Both relays OFF |

**Procedure:**

1. Connect mobile to same WiFi network
2. Open browser, navigate to ESP32 IP address
3. Execute test cases in order
4. Record actual vs. expected results

**Pass Criteria:**

- ✅ All relay commands execute within 500ms
- ✅ Relay states persist across browser refresh
- ✅ Physical relay matches virtual state (`systemState.relay1State`)
- ✅ Serial log shows each control action

**Failure Mode Coverage:**

- **Button double-click** → Toggle logic prevents oscillation
- **Simultaneous clicks** → HTTP POST queue prevents race conditions

**How This Improves Reliability:**  
Validates that virtual state (software) and physical state (hardware) remain synchronized under user interaction.

---

### FT-3: Temperature Sensor Reading

**Objective:** Verify accurate temperature measurement and display.

**Procedure:**

1. Allow DHT11 to stabilize for 5 minutes at room temperature
2. Record baseline temperature from web interface
3. Apply heat source (hair dryer) at 20cm distance for 30 seconds
4. Observe temperature increase on web interface
5. Remove heat source, wait 2 minutes
6. Verify temperature returns to baseline ±2°C

**Test Data:**

| Time (sec) | Expected Temp Range (°C) | Actual Temp (°C) | Pass/Fail |
|------------|--------------------------|------------------|-----------|
| 0 | 20-25 (room temp) | | |
| 30 | 25-35 (heating) | | |
| 60 | 30-40 (peak) | | |
| 120 | 22-27 (cooling) | | |

**Pass Criteria:**

- ✅ Temperature updates every 2 seconds
- ✅ Readings are within ±2°C of reference thermometer
- ✅ No NaN values displayed
- ✅ Smooth transitions (no jumps >5°C between readings)

**Failure Mode Coverage:**

- **Sensor disconnected** → Last valid value retained, no NaN shown
- **Out-of-range reading** → Filtered by TEMP_MIN/TEMP_MAX validation

**How This Improves Reliability:**  
Invalid sensor data is filtered before reaching the user interface, preventing confusing error messages and maintaining user trust.

---

### FT-4: API Endpoint Validation

**Objective:** Test REST API responses for programmatic control.

**Test Cases:**

#### FT-4.1: Status API (`GET /api/status`)

**Request:**
```bash
curl http://192.168.1.100/api/status
```

**Expected Response:**
```json
{
  "temperature": 23.5,
  "relay1": false,
  "relay2": false
}
```

**Validation:**
- ✅ HTTP 200 OK status
- ✅ Valid JSON format
- ✅ `temperature` is float with 1 decimal
- ✅ `relay1` and `relay2` are boolean

#### FT-4.2: Control API (`POST /api/control`)

**Request:**
```bash
curl -X POST http://192.168.1.100/api/control \
     -d "relay=1&action=on"
```

**Expected Response:**
```json
{
  "success": true
}
```

**Test Matrix:**

| Request Body | Expected HTTP Code | Expected Relay Action |
|--------------|--------------------|-----------------------|
| `relay=1&action=on` | 200 | Relay 1 turns ON |
| `relay=1&action=off` | 200 | Relay 1 turns OFF |
| `relay=1&action=toggle` | 200 | Relay 1 toggles state |
| `relay=2&action=on` | 200 | Relay 2 turns ON |
| `relay=3&action=on` | 400 | Error (invalid relay) |
| ` ` (empty) | 400 | Error (missing params) |

**Pass Criteria:**

- ✅ Valid requests return 200 with `{"success": true}`
- ✅ Invalid requests return 400 with `{"error": "...message"}`
- ✅ Response time < 100ms for all requests

**How This Improves Reliability:**  
API input validation prevents malformed requests from crashing the system or causing undefined behavior.

---

### FT-5: WiFi Connection Recovery

**Objective:** Verify automatic reconnection after WiFi loss.

**Procedure:**

1. Start ESP32 with normal WiFi connection
2. Verify web interface is accessible
3. **Disconnect WiFi:** Turn off router or block MAC address
4. Wait 35 seconds (WiFi check interval + 5 sec buffer)
5. Observe Serial Monitor for reconnection attempts
6. **Restore WiFi:** Turn on router or unblock MAC
7. Wait 20 seconds
8. Verify web interface is accessible again

**Expected Serial Output:**

```
[WiFi] Connected OK - Signal: -45 dBm
[WiFi] Connected OK - Signal: -45 dBm
[WiFi] Connection lost! Attempting to reconnect...
[WiFi] Connecting to WiFi...
.......
[WiFi] Connection FAILED!
[WiFi] System will continue trying to reconnect...
[WiFi] Connecting to WiFi...
....
[WiFi] Connected successfully!
[WiFi] IP Address: 192.168.1.100
```

**Pass Criteria:**

- ✅ System detects WiFi loss within 30 seconds
- ✅ Automatic reconnection attempts start immediately
- ✅ System does NOT crash or reboot
- ✅ Relay states are preserved during WiFi outage
- ✅ Web interface returns to normal after reconnection

**Failure Mode Coverage:**

- **Router reboot** → ESP32 waits and reconnects automatically
- **Network congestion** → Timeout prevents infinite waiting
- **DHCP IP change** → New IP address is logged

**How This Improves Reliability:**  
System operates continuously through WiFi interruptions without user intervention, critical for 24/7 operation.

---

## Reliability Testing

### RT-1: 24-Hour Burn-In Test

**Objective:** Verify system stability over extended operation.

**Setup:**

1. Connect ESP32 with all sensors and relays
2. Place in controlled environment (20-25°C)
3. Start test at 9:00 AM
4. Enable Serial logging to file

**Monitoring Checklist (every 4 hours):**

| Time | WiFi Status | Temp Reading | Relay 1 State | Relay 2 State | Uptime | Notes |
|------|-------------|--------------|---------------|---------------|--------|-------|
| 09:00 | | | OFF | OFF | 0h | Test start |
| 13:00 | | | | | 4h | |
| 17:00 | | | | | 8h | |
| 21:00 | | | | | 12h | |
| 01:00 | | | | | 16h | |
| 05:00 | | | | | 20h | |
| 09:00 | | | | | 24h | Test end |

**Pass Criteria:**

- ✅ Zero unexpected reboots (check `millis()` for continuous uptime)
- ✅ WiFi maintains connection >99% of time
- ✅ Temperature readings remain within ±5°C of room temp
- ✅ Relay control responsive at all times
- ✅ Memory usage stable (no memory leaks)

**Monitoring Commands:**

```cpp
// Add to handleStatus() for diagnostics:
Serial.print("Uptime: ");
Serial.print(millis() / 1000 / 60); // Minutes
Serial.print(" min, Free Heap: ");
Serial.println(ESP.getFreeHeap());
```

**Failure Mode Coverage:**

- **Memory leak** → Heap size decreases over time → System eventually crashes
- **WiFi stack stall** → Connection drops after hours of operation
- **Watchdog timeout** → System reboots unexpectedly

**How This Improves Reliability:**  
Exposes issues that only manifest after extended runtime (memory leaks, timer overflows, resource exhaustion).

---

### RT-2: Power Cycle Recovery Test

**Objective:** Verify fail-safe operation during power interruptions.

**Procedure:**

1. Set Relay 1 = ON, Relay 2 = OFF
2. Note temperature reading
3. **Power Off:** Disconnect USB power
4. Wait 10 seconds
5. **Power On:** Reconnect USB power
6. Observe boot sequence
7. Check relay states immediately after boot

**Expected Behavior:**

| Test Stage | Relay 1 | Relay 2 | Temperature Display |
|------------|---------|---------|---------------------|
| Before power-off | ON | OFF | 23.5°C (actual reading) |
| During power-off | OFF (no power) | OFF | — |
| After power-on (boot) | **OFF** | **OFF** | 0.0°C (default) |
| After 5 seconds | OFF | OFF | 23.5°C (new reading) |

**Pass Criteria:**

- ✅ **CRITICAL:** Both relays start OFF after reboot (fail-safe)
- ✅ System boots successfully within 5 seconds
- ✅ WiFi reconnects within 20 seconds
- ✅ Temperature updates within 5 seconds
- ✅ Previous relay states do NOT persist (security feature)

**Why Relays Don't Persist:**

This is **intentional** for safety:
- Prevents relay being ON during unintended reboots
- User must manually turn devices back ON (conscious action)
- Alternative: Add EEPROM persistence (covered in advanced testing)

**Failure Mode Coverage:**

- **Power glitch** → System resets to safe state automatically
- **Brown-out** → Relays default to OFF due to active-LOW design
- **Incomplete boot** → Fail-safe GPIO initialization in `setup()`

**How This Improves Reliability:**  
Guarantees system returns to a safe state after any power event, preventing dangerous scenarios like unattended heating elements remaining ON.

---

### RT-3: Temperature Sensor Fault Injection

**Objective:** Verify graceful handling of sensor failures.

**Procedure:**

1. System running normally with valid temperature readings
2. **Inject Fault:** Disconnect DHT11 data wire (GPIO 15)
3. Wait 5 seconds
4. Observe Serial Monitor and web interface
5. Reconnect DHT11 data wire
6. Wait 5 seconds
7. Verify recovery

**Expected Behavior:**

```
[SENSOR] Temperature: 23.4°C
[SENSOR] Temperature: 23.5°C
[SENSOR] ERROR: Failed to read from DHT11 (NaN)
[SENSOR] Check wiring and 10kΩ pull-up resistor
[SENSOR] ERROR: Failed to read from DHT11 (NaN)
[SENSOR] Temperature: 23.4°C  ← Recovered
[SENSOR] Temperature: 23.5°C
```

**Web Interface Behavior:**

- ❌ **Bad:** Display shows "NaN" or "ERROR" (confuses users)
- ✅ **Good:** Display shows last valid temperature (23.5°C)
- ✅ **Best:** Display shows last valid temperature + warning icon (future enhancement)

**Pass Criteria:**

- ✅ System does NOT crash or reboot
- ✅ Serial log shows error messages (for debugging)
- ✅ Web interface displays last valid temperature
- ✅ `sensorErrorCount` increments (tracked in system state)
- ✅ System recovers automatically when sensor reconnected
- ✅ Relays remain controllable during sensor fault

**Failure Mode Coverage:**

- **Sensor unplugged** → Handled gracefully
- **Sensor malfunction** → Invalid data filtered
- **Wiring short** → Out-of-range readings rejected

**How This Improves Reliability:**  
System continues operating when non-critical sensors fail, maintaining partial functionality instead of total failure.

---

### RT-4: Multiple Client Stress Test

**Objective:** Verify web server handles concurrent connections.

**Procedure:**

1. Open web interface on **3 different devices simultaneously:**
   - Mobile phone browser
   - Tablet browser
   - Laptop browser
2. All devices perform random actions for 2 minutes:
   - Click relay buttons randomly
   - Refresh page frequently
   - Open/close browser tabs
3. Monitor ESP32 Serial output for errors

**Test Script (Optional - Run on Laptop):**

```bash
# Bash script to simulate multiple clients
for i in {1..50}; do
  curl http://192.168.1.100/api/status &
  curl -X POST http://192.168.1.100/api/control -d "relay=1&action=toggle" &
  sleep 0.1
done
wait
```

**Pass Criteria:**

- ✅ All clients receive responses (no timeouts)
- ✅ Response time remains < 500ms
- ✅ Relay states stay synchronized across all clients
- ✅ No HTTP 500 errors or system crashes
- ✅ ESP32 does not reboot during test

**Failure Mode Coverage:**

- **Connection queue overflow** → Older connections dropped gracefully
- **Race condition on relay control** → Virtual state prevents inconsistency
- **Memory exhaustion** → Connection limit prevents heap overflow

**How This Improves Reliability:**  
Ensures system handles real-world scenarios where multiple family members control devices simultaneously.

---

## Stress Testing

### ST-1: WiFi Interference Test

**Objective:** Verify operation in poor WiFi conditions.

**Procedure:**

1. Place ESP32 at maximum range from router
2. Verify WiFi signal strength: `WiFi.RSSI()` should be < -70 dBm
3. Operate system normally for 10 minutes
4. Introduce interference:
   - Start microwave oven nearby (2.4GHz interference)
   - Enable Bluetooth on multiple devices
   - Use WiFi analyzer to confirm channel congestion
5. Continue operating for 10 minutes
6. Monitor connection stability

**Expected RSSI Values:**

| Signal Quality | RSSI (dBm) | Expected Behavior |
|----------------|------------|-------------------|
| Excellent | -30 to -50 | Perfect operation |
| Good | -51 to -60 | Normal operation |
| Fair | -61 to -70 | Occasional delays |
| Weak | -71 to -80 | Frequent reconnections |
| Very Weak | -81 to -90 | Connection unstable |

**Pass Criteria:**

- ✅ System maintains connection with RSSI > -75 dBm
- ✅ If connection drops, reconnects within 30 seconds
- ✅ Relay control remains functional (may be slower)
- ✅ Temperature updates continue (may have gaps)

**Failure Mode Coverage:**

- **Weak signal** → Reconnection logic kicks in
- **Packet loss** → HTTP timeout prevents infinite waiting
- **Channel congestion** → TCP retransmission handles dropped packets

**How This Improves Reliability:**  
Validates system works in real homes where WiFi is imperfect (thick walls, multiple devices, interference).

---

### ST-2: Rapid Command Flood Test

**Objective:** Prevent denial-of-service through command spam.

**Procedure:**

1. Create test script to send 100 relay toggle commands in rapid succession
2. Execute script while monitoring ESP32

**Test Script:**

```bash
# Send 100 toggle commands as fast as possible
for i in {1..100}; do
  curl -X POST http://192.168.1.100/api/control \
       -d "relay=1&action=toggle" \
       --max-time 2 &
done
wait
```

**Expected Behavior:**

| Metric | Expected Value | Failure Indicator |
|--------|----------------|-------------------|
| Relay toggles | 50-100 (at least 50% success) | < 25 toggles |
| ESP32 uptime | Continuous (no reboot) | Reboot detected |
| Response time | < 2 seconds per request | Timeout errors |
| Final relay state | Defined (ON or OFF) | Oscillating/stuck |

**Pass Criteria:**

- ✅ ESP32 does NOT reboot or crash
- ✅ At least 50% of commands execute successfully
- ✅ Final relay state is deterministic (not stuck in undefined state)
- ✅ System returns to normal operation after flood

**Failure Mode Coverage:**

- **TCP connection exhaustion** → Server queues requests gracefully
- **Watchdog timeout** → `delay(10)` in loop prevents starvation
- **GPIO race condition** → Physical relay can't toggle faster than ~50ms

**How This Improves Reliability:**  
Prevents malicious users or buggy apps from crashing your smart home system with command spam.

---

### ST-3: Thermal Stress Test

**Objective:** Verify operation at temperature extremes.

**Procedure:**

**Phase 1: Cold Test**
1. Place ESP32 in refrigerator (4°C) for 1 hour (powered off)
2. Remove and immediately power on
3. Verify boot sequence and functionality

**Phase 2: Heat Test**
1. Place ESP32 in enclosed box with hair dryer (simulate ~40°C ambient)
2. Run system for 30 minutes
3. Monitor ESP32 internal temperature: `temperatureRead()` (ESP32 internal sensor)

**Expected Results:**

| Temperature Range | Expected Behavior | Failure Indicator |
|-------------------|-------------------|-------------------|
| 0°C - 10°C | Normal operation, slower WiFi | Boot failure |
| 10°C - 30°C | Optimal performance | — |
| 30°C - 50°C | Normal operation, WiFi may be unstable | Unexpected reboot |
| 50°C+ | **Risk:** Component damage, thermal throttling | Physical damage |

**Pass Criteria:**

- ✅ System boots successfully at 4°C
- ✅ System operates normally at 40°C ambient
- ✅ DHT11 readings adjust to ambient temperature
- ✅ No thermal shutdowns (ESP32 limit is ~85°C internal)

**Safety Warning:**  
⚠️ DO NOT exceed 50°C ambient - risk of permanent damage to ESP32 and DHT11.

**How This Improves Reliability:**  
Ensures system works in real-world environments (unheated garage in winter, attic in summer).

---

### ST-4: Extended Sensor Error Recovery

**Objective:** Verify system handles prolonged sensor failure.

**Procedure:**

1. Disconnect DHT11 sensor
2. Leave disconnected for **1 hour**
3. Continue operating web interface (relay control only)
4. Reconnect DHT11 after 1 hour
5. Verify recovery without reboot

**Expected Behavior:**

```
[SENSOR] ERROR: Failed to read from DHT11 (NaN)
[SENSOR] ERROR: Failed to read from DHT11 (NaN)
... (1800+ error messages over 1 hour) ...
[SENSOR] Temperature: 23.4°C  ← Recovered
```

**Pass Criteria:**

- ✅ System does NOT reboot despite 1800+ consecutive errors
- ✅ Web interface remains accessible
- ✅ Relay control continues working
- ✅ Temperature display shows last valid value (or 0.0°C)
- ✅ Automatic recovery when sensor reconnected

**Failure Mode Coverage:**

- **Error counter overflow** → `int sensorErrorCount` won't overflow at 2000 errors
- **Memory leak from error logging** → Serial printing doesn't allocate heap
- **Watchdog timeout** → Sensor read function returns quickly even on failure

**How This Improves Reliability:**  
System remains partially functional when components fail, allowing user to continue controlling relays while troubleshooting sensors.

---

## Data Validation

### DV-1: Temperature Accuracy Calibration

**Objective:** Validate DHT11 accuracy against reference thermometer.

**Equipment:**

- Calibrated digital thermometer (±0.5°C accuracy)
- ESP32 with DHT11
- Controlled environment (room without drafts)

**Procedure:**

1. Place DHT11 and reference thermometer side-by-side (5cm apart)
2. Wait 10 minutes for thermal equilibrium
3. Record 20 readings at 30-second intervals
4. Calculate mean, standard deviation, and error

**Data Collection Template:**

| Reading # | Reference Temp (°C) | DHT11 Temp (°C) | Error (°C) | Time |
|-----------|---------------------|-----------------|------------|------|
| 1 | 23.5 | 24.0 | +0.5 | 00:00 |
| 2 | 23.5 | 23.0 | -0.5 | 00:30 |
| ... | | | | |
| 20 | 23.6 | 24.0 | +0.4 | 09:30 |

**Statistical Analysis:**

```
Mean Error = (Sum of all errors) / 20
Standard Deviation = sqrt(variance)
Max Error = Maximum absolute error
```

**Pass Criteria:**

- ✅ Mean error < ±2.0°C (DHT11 datasheet spec)
- ✅ Standard deviation < 1.0°C
- ✅ No readings outside TEMP_MIN (-10°C) to TEMP_MAX (60°C)

**DHT11 vs DHT22 Comparison:**

| Metric | DHT11 | DHT22 |
|--------|-------|-------|
| Temp Accuracy | ±2.0°C | ±0.5°C |
| Humidity Accuracy | ±5% | ±2% |
| Sampling Rate | 1 Hz (1 sec) | 0.5 Hz (2 sec) |
| Cost | $2-3 | $5-8 |

**How This Improves Reliability:**  
Confirms sensor readings are trustworthy, preventing false alarms (e.g., activating cooling when temperature is actually normal).

---

### DV-2: Relay State Consistency Check

**Objective:** Verify relay physical state matches software state.

**Procedure:**

1. Add validation function to code:

```cpp
// Add to loop() every 10 seconds
void validateRelayState() {
    // For active-LOW relays: LOW = ON, HIGH = OFF
    bool relay1Physical = (digitalRead(RELAY1_PIN) == LOW);
    bool relay2Physical = (digitalRead(RELAY2_PIN) == LOW);
    
    if (relay1Physical != systemState.relay1State) {
        Serial.println("ERROR: Relay 1 state mismatch!");
        Serial.print("Software: ");
        Serial.print(systemState.relay1State ? "ON" : "OFF");
        Serial.print(", Hardware: ");
        Serial.println(relay1Physical ? "ON" : "OFF");
    }
    
    if (relay2Physical != systemState.relay2State) {
        Serial.println("ERROR: Relay 2 state mismatch!");
    }
}
```

2. Run system for 1 hour with random relay toggles
3. Monitor Serial output for mismatch errors

**Pass Criteria:**

- ✅ Zero state mismatches during 1-hour test
- ✅ If mismatch detected, system logs error (doesn't crash)

**Failure Mode Coverage:**

- **GPIO glitch** → Detected and logged
- **Relay module failure** → Physical relay stuck while software thinks it changed
- **Electromagnetic interference** → Noise causes relay to flip unexpectedly

**How This Improves Reliability:**  
Detects "silent failures" where software thinks relay changed but hardware didn't respond.

---

### DV-3: JSON Response Format Validation

**Objective:** Ensure API always returns valid, parseable JSON.

**Test Cases:**

| Condition | API Call | Expected JSON | Validation |
|-----------|----------|---------------|------------|
| Normal operation | `GET /api/status` | `{"temperature":23.5,"relay1":false,"relay2":false}` | Valid JSON, all fields present |
| Sensor error | `GET /api/status` | `{"temperature":0.0,"relay1":false,"relay2":false}` | Valid JSON, temperature = 0.0 (not NaN or null) |
| Invalid control | `POST /api/control` (empty) | `{"error":"Missing parameters"}` | Valid JSON, error field present |
| Valid control | `POST /api/control` (relay=1) | `{"success":true}` | Valid JSON, success = true |

**Validation Tool:**

```bash
# Test JSON validity using jq
curl http://192.168.1.100/api/status | jq .

# Expected output: Parsed JSON
# Failure output: "parse error: Invalid numeric literal at line 1, column 10"
```

**Pass Criteria:**

- ✅ All API responses are valid JSON (can be parsed by `jq` or browser)
- ✅ No responses contain raw strings like "NaN" or "undefined"
- ✅ Numeric fields are always numbers (not strings)
- ✅ Boolean fields are always true/false (not 1/0 or "true"/"false")

**How This Improves Reliability:**  
Mobile apps and automation tools can reliably parse responses without error handling for malformed data.

---

### DV-4: Input Boundary Testing

**Objective:** Verify system handles edge cases in API inputs.

**Test Matrix:**

| Test Case | Input | Expected Result | Reason |
|-----------|-------|-----------------|--------|
| DV-4.1 | `relay=1&action=on` | Success | Valid input |
| DV-4.2 | `relay=0&action=on` | Error 400 | Relay 0 doesn't exist |
| DV-4.3 | `relay=3&action=on` | Error 400 | Only 2 relays available |
| DV-4.4 | `relay=-1&action=on` | Error 400 | Negative relay number |
| DV-4.5 | `relay=1&action=explode` | Error 400 | Invalid action |
| DV-4.6 | `relay=1` (missing action) | Error 400 | Missing required parameter |
| DV-4.7 | ` ` (empty body) | Error 400 | No parameters |
| DV-4.8 | `relay=999999&action=on` | Error 400 | Integer overflow |
| DV-4.9 | `relay=abc&action=on` | Error 400 | Non-numeric relay |

**Implementation (Add to handleControl):**

```cpp
void handleControl() {
    // Existing parameter checks
    if (!server.hasArg("relay") || !server.hasArg("action")) {
        server.send(400, "application/json", "{\"error\":\"Missing parameters\"}");
        return;
    }
    
    int relayNum = server.arg("relay").toInt();
    
    // NEW: Boundary validation
    if (relayNum < 1 || relayNum > 2) {
        server.send(400, "application/json", "{\"error\":\"Invalid relay number (1-2 only)\"}");
        return;
    }
    
    String action = server.arg("action");
    if (action != "on" && action != "off" && action != "toggle") {
        server.send(400, "application/json", "{\"error\":\"Invalid action (on/off/toggle only)\"}");
        return;
    }
    
    // Continue with normal processing...
}
```

**Pass Criteria:**

- ✅ All invalid inputs return 400 Bad Request
- ✅ System never crashes on malformed input
- ✅ Error messages are descriptive (help user fix request)

**How This Improves Reliability:**  
Prevents crashes or undefined behavior from malicious or buggy API clients.

---

## Test Results Template

### Test Execution Log

**Project:** Simple Smart Home  
**Tester:** ___________________  
**Date:** ___________________  
**Hardware Version:** ___________________  
**Firmware Version:** ___________________

### Summary Table

| Test ID | Test Name | Result | Duration | Notes |
|---------|-----------|--------|----------|-------|
| FT-1 | Power-On Self-Test | ⬜ Pass ⬜ Fail | | |
| FT-2 | Relay Control | ⬜ Pass ⬜ Fail | | |
| FT-3 | Temperature Sensor | ⬜ Pass ⬜ Fail | | |
| FT-4 | API Validation | ⬜ Pass ⬜ Fail | | |
| FT-5 | WiFi Recovery | ⬜ Pass ⬜ Fail | | |
| RT-1 | 24-Hour Burn-In | ⬜ Pass ⬜ Fail | 24h | |
| RT-2 | Power Cycle | ⬜ Pass ⬜ Fail | | |
| RT-3 | Sensor Fault | ⬜ Pass ⬜ Fail | | |
| RT-4 | Multiple Clients | ⬜ Pass ⬜ Fail | | |
| ST-1 | WiFi Interference | ⬜ Pass ⬜ Fail | | |
| ST-2 | Command Flood | ⬜ Pass ⬜ Fail | | |
| ST-3 | Thermal Stress | ⬜ Pass ⬜ Fail | | |
| ST-4 | Sensor Error Recovery | ⬜ Pass ⬜ Fail | 1h | |
| DV-1 | Temp Accuracy | ⬜ Pass ⬜ Fail | | Error: ___°C |
| DV-2 | Relay Consistency | ⬜ Pass ⬜ Fail | | |
| DV-3 | JSON Validation | ⬜ Pass ⬜ Fail | | |
| DV-4 | Input Boundaries | ⬜ Pass ⬜ Fail | | |

**Overall Result:** ⬜ All Tests Pass ⬜ Some Tests Failed

---

## Common Failure Modes

### Failure Mode Analysis

| Failure Mode | Symptom | Root Cause | Detection Method | Fix |
|--------------|---------|------------|------------------|-----|
| **Boot Loop** | ESP32 reboots every 5-10 seconds | Watchdog timeout in `setup()` or `loop()` | Serial monitor shows repeated boot messages | Add `delay(10)` in loop, remove blocking code |
| **WiFi Won't Connect** | Stuck at "Connecting..." | Wrong SSID/password, 5GHz network | Serial: timeout after 15 seconds | Verify 2.4GHz network, check credentials |
| **Relay Stuck ON** | Relay won't turn OFF | Active-LOW logic inverted | Multimeter: GPIO reads LOW when should be HIGH | Check `digitalWrite(RELAY_PIN, HIGH)` for OFF |
| **Temperature Shows NaN** | Web shows "NaN" or 0.0 | DHT11 disconnected or no pull-up | Serial: "Failed to read from DHT11" | Check wiring, add 10kΩ pull-up resistor |
| **Web Page Won't Load** | Browser shows "Connection refused" | ESP32 not connected to WiFi | Serial: no IP address displayed | Check WiFi credentials, router settings |
| **Relay Oscillates** | Relay clicks rapidly ON/OFF | Toggle command sent twice (double-click) | Visual: relay LED flickers | Add debouncing in JavaScript |
| **Memory Leak** | System crashes after hours | Heap exhaustion from string concatenation | Serial: `Free Heap` decreases over time | Use `String.reserve()` or pre-allocate buffers |
| **Sensor Read Timeout** | Temperature updates stop | Sensor read blocking loop | Serial: no sensor messages | Use non-blocking sensor library |

---

## Interview Preparation Questions

### Testing & Reliability Questions

**Q1: Why test at all? Isn't the code obviously correct?**

**Answer:** Code that "works on my desk" often fails in production because:
- **Environmental factors:** WiFi interference, temperature extremes, power fluctuations
- **Edge cases:** What happens when sensor disconnects during a reading?
- **Integration issues:** Components work individually but fail together
- **Time-dependent bugs:** Memory leaks only appear after hours of operation

**Testing moves from "it worked once" to "it works reliably under all conditions."**

---

**Q2: What's the difference between functional and reliability testing?**

**Answer:**
- **Functional:** "Does feature X work?" (answer is binary: yes/no)
- **Reliability:** "Does feature X work consistently over time?" (answer is percentage: 99.9% uptime)

**Example:**
- Functional test: "Can I turn on the light?" → Yes (single button click works)
- Reliability test: "Does the light respond correctly after 10,000 button clicks over 24 hours?" → 99.8% success rate

---

**Q3: How would you prioritize these tests if you only had 2 hours?**

**Priority Order:**
1. **FT-1 (POST)** - If it doesn't boot, nothing else matters
2. **FT-2 (Relay Control)** - Core functionality must work
3. **RT-2 (Power Cycle)** - Fail-safe defaults are critical
4. **DV-4 (Input Validation)** - Security and crash prevention
5. **RT-1 (24-hour)** - Run overnight if possible

**Reasoning:** Focus on "showstopper" bugs first, then stability, then edge cases.

---

**Q4: Your system passes all tests but users report random reboots. How do you debug?**

**Answer:**
1. **Add logging:** Track `millis()` uptime and last function called before reboot
2. **Watchdog timer:** Likely cause - some code path blocks for >1 second
3. **Memory profiling:** Check if heap usage grows over time (memory leak)
4. **Hardware issue:** Verify power supply can handle inrush current when relays switch
5. **Environmental:** Check for electrical noise from relay coils causing brownouts

**Root cause:** Usually watchdog timeout from blocking WiFi operations or sensor reads.

---

**Q5: Explain the difference between stress testing and reliability testing with an example from this project.**

**Answer:**

| Aspect | Reliability Testing | Stress Testing |
|--------|---------------------|----------------|
| **Goal** | Normal operation for long duration | Push system beyond normal limits |
| **Example** | RT-1: 24-hour burn-in at 25°C | ST-3: Run at 45°C for 30 minutes |
| **Pass Criteria** | Zero failures | Graceful degradation (no crash) |
| **Real-World Analog** | Daily use for a month | Heatwave or power surge |

**Why both matter:**
- Reliability finds bugs that appear over time (memory leaks)
- Stress testing finds breaking points and safety margins

---

## Conclusion

### Testing Philosophy Summary

**The Goal of Testing:**

> "Testing doesn't prove the system works. It only increases our confidence that it won't fail catastrophically in production."

### Reliability Improvements by Test Category

| Test Category | Reliability Improvement | Failure Prevention |
|---------------|-------------------------|---------------------|
| **Functional** | Validates features work as designed | Prevents shipping broken features |
| **Reliability** | Ensures 24/7 operation without intervention | Prevents random crashes, memory leaks |
| **Stress** | Validates graceful degradation under extreme conditions | Prevents catastrophic failures (fire, data loss) |
| **Data Validation** | Ensures sensor data is trustworthy | Prevents false alarms, incorrect automation |

### Final Checklist Before Deployment

- [ ] All functional tests pass (FT-1 through FT-5)
- [ ] 24-hour burn-in test completed successfully
- [ ] Power cycle recovery tested (fail-safe defaults verified)
- [ ] WiFi reconnection tested (network outage simulation)
- [ ] Temperature accuracy validated (within ±2°C)
- [ ] Relay state consistency verified
- [ ] API boundary testing completed
- [ ] Serial logs reviewed for warnings/errors
- [ ] Thermal stress test passed (if deploying in hot environment)
- [ ] Documentation updated with test results

### Next Steps

1. **Execute all tests** and record results in template
2. **Fix any failures** and retest
3. **Deploy to production** with monitoring
4. **Collect telemetry** (uptime, error rates, response times)
5. **Iterate** based on real-world data

---

**Document End**
