# Testing Strategy for ESP32 Smart Home Automation System

## Testing Philosophy

This testing strategy follows embedded systems best practices:
- **Validation over verification** - Test what matters in real-world use
- **Bottom-up approach** - Test components before integration
- **Automated where possible** - Manual where necessary
- **Safety first** - Critical safety features tested thoroughly

---

## 1. Hardware Validation Tests

### 1.1 Power Supply Test
**Objective:** Verify stable power delivery  
**Prerequisites:** Multimeter, 5V 2A power supply

**Procedure:**
1. Measure voltage at ESP32 5V pin: **Expected: 4.75-5.25V**
2. Measure voltage at 3.3V pin: **Expected: 3.2-3.4V**
3. Load test with all relays ON: **Expected: No voltage drop >0.2V**
4. Check current draw: **Expected: <1.5A total**

**Pass Criteria:**
- ✅ All voltages within ±5% tolerance
- ✅ No brownouts when relays activate
- ✅ No overheating after 30 min operation

---

### 1.2 GPIO Pin Test
**Objective:** Verify all pins functional  
**Prerequisites:** Multimeter, LED with resistor

**Procedure:**
```cpp
// Test each output pin
void testGPIO() {
  int pins[] = {12, 14, 27, 26, 2};
  for (int pin : pins) {
    pinMode(pin, OUTPUT);
    digitalWrite(pin, HIGH);
    delay(500);
    // Measure: Should read ~3.3V
    digitalWrite(pin, LOW);
    delay(500);
    // Measure: Should read ~0V
  }
}
```

**Pass Criteria:**
- ✅ Each pin toggles HIGH (~3.3V) and LOW (~0V)
- ✅ No stuck-at-fault conditions
- ✅ Input pins read correctly (PIR)

---

## 2. Sensor Validation Tests

### 2.1 DHT22 Temperature Test
**Objective:** Verify accurate temperature reading

**Test Setup:**
- Reference thermometer (calibrated)
- Controlled environment (room temperature)

**Procedure:**
1. Place DHT22 and reference thermometer together
2. Wait 5 minutes for stabilization
3. Read ESP32 serial output
4. Compare readings

**Expected Results:**
```
ESP32 Reading: 23.5°C
Reference: 23.0°C
Tolerance: ±2°C
```

**Pass Criteria:**
- ✅ Difference < 2°C from reference
- ✅ No NaN readings
- ✅ Stable readings (variance < 1°C over 1 minute)

**Test Code:**
```cpp
void testDHT() {
  Serial.println("=== DHT22 Test ===");
  for (int i = 0; i < 10; i++) {
    float temp = dht.readTemperature();
    float humid = dht.readHumidity();
    
    if (isnan(temp) || isnan(humid)) {
      Serial.println("FAIL: NaN reading");
    } else {
      Serial.printf("T: %.1f°C, H: %.1f%%\n", temp, humid);
    }
    delay(2000);
  }
}
```

---

### 2.2 Humidity Accuracy Test
**Objective:** Validate humidity readings

**Test Scenarios:**
1. **Normal conditions:** 40-60% RH (room)
2. **High humidity:** >70% RH (bathroom after shower)
3. **Low humidity:** <30% RH (near heater)

**Pass Criteria:**
- ✅ Readings match expected environment
- ✅ No out-of-range values (0-100%)
- ✅ Response time < 10 seconds to environmental change

---

### 2.3 PIR Motion Detection Test
**Objective:** Verify motion detection reliability

**Procedure:**
1. No motion for 30 seconds → **Expected: false**
2. Wave hand in front of sensor → **Expected: true within 2s**
3. Stand still → **Expected: false within 5s**
4. Repeat 10 times

**Pass Criteria:**
- ✅ 100% detection rate (no false negatives)
- ✅ <10% false positive rate
- ✅ Detection range: 3-7 meters

**Test Code:**
```cpp
void testPIR() {
  Serial.println("=== PIR Test ===");
  Serial.println("Wave hand when ready...");
  
  unsigned long startTime = millis();
  bool detected = false;
  
  while (millis() - startTime < 10000) {
    if (digitalRead(PIR_PIN)) {
      detected = true;
      Serial.println("PASS: Motion detected!");
      break;
    }
    delay(100);
  }
  
  if (!detected) Serial.println("FAIL: No motion detected");
}
```

---

## 3. Actuator Tests

### 3.1 Relay Switching Test
**Objective:** Verify relay operation

**Procedure:**
For each relay (1, 2, 3):
1. Send ON command via web interface
2. Listen for audible click
3. Measure voltage across COM-NO terminals
4. Send OFF command
5. Verify relay opens

**Test Matrix:**
| Relay | GPIO | Command | Expected Click | COM-NO Voltage |
|-------|------|---------|----------------|----------------|
| 1     | 12   | ON      | Yes            | ~0V (closed)   |
| 1     | 12   | OFF     | Yes            | Open circuit   |
| 2     | 14   | ON/OFF  | Yes/Yes        | -              |
| 3     | 27   | ON/OFF  | Yes/Yes        | -              |

**Pass Criteria:**
- ✅ All relays click on state change
- ✅ No chattering or bouncing
- ✅ <50ms switching time

---

### 3.2 Relay Endurance Test
**Objective:** Verify reliability over time

**Procedure:**
```cpp
void relayEnduranceTest() {
  Serial.println("=== Relay Endurance Test ===");
  for (int i = 0; i < 1000; i++) {
    digitalWrite(RELAY1_PIN, LOW);  // ON
    delay(100);
    digitalWrite(RELAY1_PIN, HIGH); // OFF
    delay(100);
    
    if (i % 100 == 0) {
      Serial.printf("Cycles: %d\n", i);
    }
  }
  Serial.println("PASS: 1000 cycles completed");
}
```

**Pass Criteria:**
- ✅ Complete 1000 cycles without failure
- ✅ No degradation in switching performance
- ✅ No overheating of relay module

---

## 4. Network & Communication Tests

### 4.1 WiFi Connection Test
**Objective:** Validate WiFi stability

**Procedure:**
1. Power on ESP32
2. Monitor serial for connection status
3. Verify IP address assignment
4. Check signal strength (RSSI)

**Expected Output:**
```
[WIFI] Connecting to TestNetwork...
[WIFI] Connected!
[WIFI] IP Address: 192.168.1.100
[WIFI] Signal Strength: -45 dBm
```

**Pass Criteria:**
- ✅ Connection within 30 seconds
- ✅ RSSI > -70 dBm (good signal)
- ✅ Valid IP address assigned

---

### 4.2 WiFi Reconnection Test
**Objective:** Verify auto-reconnect functionality

**Procedure:**
1. System connected and running
2. Disable WiFi on router (or turn off router)
3. Wait 30 seconds
4. Re-enable WiFi
5. Monitor ESP32 reconnection

**Expected Behavior:**
- Serial shows: `[WARNING] WiFi disconnected, reconnecting...`
- System attempts reconnection every 30s
- Successful reconnection within 2 minutes

**Pass Criteria:**
- ✅ Automatic reconnection without manual intervention
- ✅ System continues operating during disconnection
- ✅ No data loss or state corruption

---

### 4.3 Web Server Load Test
**Objective:** Test server under concurrent requests

**Test Tool:** curl or Postman

**Procedure:**
```bash
# Bash script for load testing
for i in {1..50}; do
  curl -s http://<ESP32-IP>/api/status &
done
wait
```

**Pass Criteria:**
- ✅ Handle 50 concurrent requests without crash
- ✅ Response time < 500ms per request
- ✅ No memory leaks (check free heap)

---

### 4.4 API Endpoint Tests

**GET /api/status**
```bash
curl http://192.168.1.100/api/status
```
**Expected Response:**
```json
{
  "temperature": 24.5,
  "humidity": 55.0,
  "motion": false,
  "relay1": false,
  "relay2": false,
  "relay3": false,
  "autoMode": false,
  "uptime": 120,
  "freeHeap": 250000,
  "rssi": -50
}
```

**POST /api/control**
```bash
curl -X POST -d "relay=1&action=on" http://192.168.1.100/api/control
```
**Expected:** Relay 1 turns ON, returns `{"success":true}`

**Pass Criteria:**
- ✅ All fields present in JSON
- ✅ Valid data types
- ✅ Control commands execute correctly

---

## 5. Functional Integration Tests

### 5.1 Auto Mode - Motion-to-Light Test
**Objective:** Verify automated lighting control

**Procedure:**
1. Enable auto mode via web UI
2. Verify `state.autoMode = true` in serial
3. Trigger PIR sensor (wave hand)
4. Observe: Light (Relay 1) turns ON
5. Stand still for 30+ seconds
6. Observe: Light turns OFF

**Pass Criteria:**
- ✅ Light responds within 2s of motion
- ✅ Light stays ON during continuous motion
- ✅ Light turns OFF exactly 30s after last motion

---

### 5.2 Auto Mode - Temperature-to-Fan Test
**Objective:** Verify automated climate control

**Procedure:**
1. Enable auto mode
2. Note current temperature (e.g., 24°C)
3. Heat DHT22 sensor (hair dryer, breath, warm hand)
4. When temp > 28°C: Verify fan (Relay 2) turns ON
5. Let sensor cool naturally
6. When temp < 25°C: Verify fan turns OFF

**Test Data Log:**
```
Time  | Temp  | Fan State | Expected | Result
------|-------|-----------|----------|-------
T+0   | 24.0  | OFF       | OFF      | PASS
T+30  | 29.5  | ON        | ON       | PASS
T+120 | 27.0  | ON        | ON       | PASS
T+300 | 24.5  | OFF       | OFF      | PASS
```

**Pass Criteria:**
- ✅ Fan activates at exactly 28.0°C threshold
- ✅ Fan deactivates at exactly 25.0°C threshold
- ✅ No rapid toggling (hysteresis working)

---

### 5.3 Manual Control Override Test
**Objective:** Verify manual control works in auto mode

**Procedure:**
1. Auto mode ON, Light OFF, no motion
2. Manually turn Light ON via web UI
3. Expected: Light stays ON (manual override)
4. Trigger motion
5. Expected: Auto mode does not interfere with manual state

**Pass Criteria:**
- ✅ Manual commands take precedence
- ✅ Auto mode doesn't conflict with manual control

---

## 6. Safety & Reliability Tests

### 6.1 Emergency Shutdown Test
**Objective:** Verify critical temperature safety

**Procedure:**
1. Modify code temporarily: `TEMP_MAX = 30.0`
2. Upload and restart
3. Heat sensor to trigger >30°C
4. Observe behavior

**Expected Actions:**
- Serial: `[ALERT] Temperature critical! Shutting down relays...`
- All relays turn OFF immediately
- Buzzer sounds (if connected)
- System remains responsive but devices disabled

**Pass Criteria:**
- ✅ Shutdown within 2 seconds of detection
- ✅ All relays confirmed OFF
- ✅ Buzzer alert sounds

---

### 6.2 Watchdog Timer Test
**Objective:** Verify system recovery from errors

**Test Code:**
```cpp
// Inject artificial errors
void injectErrors() {
  for (int i = 0; i < 10; i++) {
    state.errorCount++;
    delay(1000);
  }
  // Should trigger restart
}
```

**Pass Criteria:**
- ✅ System restarts when error count > 5
- ✅ Clean boot after restart
- ✅ No data corruption

---

### 6.3 Sensor Timeout Test
**Objective:** Verify system handles sensor failure

**Procedure:**
1. Disconnect DHT22 sensor
2. Monitor serial output
3. Wait 10+ seconds

**Expected:**
```
[ERROR] Invalid temperature reading
[ERROR] Invalid humidity reading
[WARNING] Sensor timeout!
```

**Pass Criteria:**
- ✅ System detects timeout within 10 seconds
- ✅ Error counter increments
- ✅ System remains stable (no crash)
- ✅ Automatically recovers when sensor reconnected

---

## 7. Long-term Stability Tests

### 7.1 24-Hour Burn-In Test
**Objective:** Verify continuous operation stability

**Procedure:**
1. Power on system
2. Enable auto mode
3. Let run for 24 hours
4. Periodically check serial logs
5. Monitor memory usage (free heap)

**Monitoring Checklist:**
- [ ] No unexpected reboots
- [ ] Free heap remains >200KB
- [ ] WiFi stays connected (or reconnects)
- [ ] Sensor readings remain valid
- [ ] Web interface responsive

**Data to Log:**
```
Hour | Free Heap | Uptime | WiFi | Temp | Errors
-----|-----------|--------|------|------|-------
1    | 245000    | 3600   | OK   | 24.5 | 0
6    | 243000    | 21600  | OK   | 23.8 | 0
12   | 242000    | 43200  | OK   | 25.1 | 0
24   | 241000    | 86400  | OK   | 24.3 | 0
```

**Pass Criteria:**
- ✅ System runs continuously for 24 hours
- ✅ Memory leak < 1% (heap stable)
- ✅ Error count < 5 total
- ✅ No crashes or hangs

---

### 7.2 Power Cycle Test
**Objective:** Verify graceful recovery from power loss

**Procedure:**
1. System running with devices ON
2. Pull power plug (simulate power outage)
3. Wait 10 seconds
4. Restore power
5. Observe boot sequence

**Pass Criteria:**
- ✅ Clean boot within 30 seconds
- ✅ WiFi reconnects automatically
- ✅ Sensor readings valid immediately
- ✅ Relays initialize to safe state (OFF)

---

## 8. Security Tests (Optional)

### 8.1 Network Vulnerability Scan
**Tools:** Nmap, Wireshark

```bash
# Port scan
nmap -sV 192.168.1.100

# Expected open ports:
# 80/tcp - HTTP web server
# No other ports should be open
```

**Pass Criteria:**
- ✅ Only port 80 open (web server)
- ✅ No SSH, Telnet, or FTP ports exposed

---

### 8.2 Input Validation Test
**Objective:** Test for injection attacks

**Procedure:**
```bash
# SQL Injection attempt (should fail harmlessly)
curl -X POST -d "relay=1; DROP TABLE--&action=on" http://192.168.1.100/api/control

# XSS attempt
curl -X POST -d "relay=<script>alert(1)</script>&action=on" http://192.168.1.100/api/control
```

**Pass Criteria:**
- ✅ No code execution
- ✅ Invalid inputs ignored safely
- ✅ System remains stable

---

## 9. Test Automation Script

### Automated Test Suite
```cpp
void runAllTests() {
  Serial.println("\n========================================");
  Serial.println("ESP32 Smart Home - Automated Test Suite");
  Serial.println("========================================\n");
  
  int passed = 0, failed = 0;
  
  // Test 1: GPIO
  if (testGPIO()) passed++; else failed++;
  
  // Test 2: DHT22
  if (testDHT()) passed++; else failed++;
  
  // Test 3: PIR
  if (testPIR()) passed++; else failed++;
  
  // Test 4: Relays
  if (testRelays()) passed++; else failed++;
  
  // Test 5: WiFi
  if (testWiFi()) passed++; else failed++;
  
  Serial.println("\n========================================");
  Serial.printf("Tests Passed: %d\n", passed);
  Serial.printf("Tests Failed: %d\n", failed);
  Serial.printf("Success Rate: %.1f%%\n", (passed*100.0)/(passed+failed));
  Serial.println("========================================\n");
}
```

---

## 10. Test Documentation Template

For each test, document:

**Test ID:** T-XXX  
**Test Name:** Descriptive name  
**Date:** YYYY-MM-DD  
**Tester:** Name  
**Result:** PASS / FAIL  
**Notes:** Observations  

**Example:**
```
Test ID: T-001
Test Name: DHT22 Temperature Accuracy
Date: 2026-01-17
Tester: John Doe
Result: PASS
Notes: Readings within ±1°C of reference. Stable over 10 min test.
```

---

## Conclusion

This testing strategy ensures:
- ✅ **Reliability** - System works under normal and edge conditions
- ✅ **Safety** - Critical failures handled gracefully
- ✅ **Robustness** - Recovery from errors and power loss
- ✅ **Performance** - Meets response time requirements
- ✅ **Maintainability** - Automated tests enable regression testing

**Recommended Test Frequency:**
- Unit tests: After every code change
- Integration tests: Weekly during development
- System tests: Before deployment
- Long-term tests: Monthly in production

**Next Steps:**
1. Run all hardware validation tests before first power-on
2. Execute functional tests after software upload
3. Perform 24-hour burn-in test before declaring production-ready
4. Document all test results for interview presentation

---

**Test Report Template Available:** `test_report_template.xlsx`  
**Automated Test Script:** Add to `SmartHomeESP32.ino` (commented out by default)
