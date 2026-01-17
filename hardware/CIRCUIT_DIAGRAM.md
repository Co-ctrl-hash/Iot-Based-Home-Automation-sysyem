# ESP32 Smart Home - Circuit Diagram & Wiring Guide

## 📐 Complete Circuit Diagram

```
                          ESP32 Smart Home Automation System
                          ==================================

                    ┌─────────────────────────────────────┐
                    │    ESP32-WROOM-32 DevKit v1         │
                    │                                     │
         DHT22      │  ┌──────────────────────────────┐  │
        ┌──────┐    │  │                              │  │
        │  VCC ├────┼──┤ 3.3V                         │  │
        │      │    │  │                              │  │     
  10kΩ  │ DATA ├────┼──┤ GPIO15                       │  │
   ┌────┤      │    │  │                              │  │
   │    │  GND ├────┼──┤ GND                          │  │
   │    └──────┘    │  │                              │  │
   │                │  │                              │  │
   └───────────────────┤ 3.3V (Pull-up resistor)     │  │
                    │  │                              │  │
     PIR Sensor     │  │                              │  │
     (HC-SR501)     │  │                              │  │
        ┌──────┐    │  │                              │  │
        │  VCC ├────┼──┤ 5V                           │  │
        │  OUT ├────┼──┤ GPIO13                       │  │
        │  GND ├────┼──┤ GND                          │  │
        └──────┘    │  │                              │  │
                    │  │                              │  │
   4-Channel        │  │         GPIO12 ──────────────┼──┼───> Relay IN1 (Light)
   Relay Module     │  │         GPIO14 ──────────────┼──┼───> Relay IN2 (Fan)
                    │  │         GPIO27 ──────────────┼──┼───> Relay IN3 (Outlet)
        ┌──────┐    │  │                              │  │
        │  VCC ├────┼──┤ 5V                           │  │
        │  GND ├────┼──┤ GND                          │  │
        │  IN1 │    │  │                              │  │
        │  IN2 │    │  │                              │  │
        │  IN3 │    │  │         GPIO26 ──────────────┼──┼───> Buzzer (+)
        │  IN4 │    │  │                              │  │
        └──────┘    │  │         GPIO2  ──────────────┼──┼───> Status LED
                    │  │                              │  │
      Buzzer        │  └──────────────────────────────┘  │
     (Optional)     │                                     │
        ┌───┐       │                                     │
        │ + │       │         GND ─────────────────────────────> Buzzer (-)
        │ - │       │                                     │
        └───┘       │                                     │
                    │       USB ←→ Computer (Programming) │
                    │                                     │
    Power Supply    │       VIN ←─ 5V (Alternative)      │
    ┌──────────┐    │       GND ←─ GND                   │
    │   5V 2A  ├───��┘                                     │
    │          │                                          │
    │   Wall   │                                          │
    │  Adapter │                                          │
    └──────────┘                                          │
                                                          │
                        ┌─────────────────────────────────┘
                        │
                        │  RELAY MODULE CONNECTIONS
                        │
        ┌───────────────┴──────────────────────────────┐
        │                                              │
        │  Relay 1 (Light Control)                    │
        │  ┌─────────────────────────────────┐        │
        │  │  COM ←─ AC Live (or DC +)       │        │
        │  │   NO ──→ Light Device            │        │
        │  │   NC     (Not used)              │        │
        │  └─────────────────────────────────┘        │
        │                                              │
        │  Relay 2 (Fan Control)                      │
        │  ┌─────────────────────────────────┐        │
        │  │  COM ←─ AC Live (or DC +)       │        │
        │  │   NO ──→ Fan Device              │        │
        │  │   NC     (Not used)              │        │
        │  └─────────────────────────────────┘        │
        │                                              │
        │  Relay 3 (Outlet Control)                   │
        │  ┌─────────────────────────────────┐        │
        │  │  COM ←─ AC Live (or DC +)       │        │
        │  │   NO ──→ Outlet Device           │        │
        │  │   NC     (Not used)              │        │
        │  └─────────────────────────────────┘        │
        │                                              │
        └──────────────────────────────────────────────┘

   ⚠️  WARNING: AC wiring shown for reference only!
   For prototyping, use low-voltage DC loads (12V LEDs, DC motors)
```

---

## 📋 Detailed Component Specifications

### ESP32 DevKit v1
- **MCU:** ESP32-WROOM-32
- **Flash:** 4MB
- **RAM:** 520KB SRAM
- **WiFi:** 802.11 b/g/n
- **Bluetooth:** Classic + BLE
- **Operating Voltage:** 3.3V (5V tolerant pins)
- **USB:** Micro-USB for programming
- **Dimensions:** 48mm × 25mm

**Pin Configuration:**
```
       EN          3V3    ┌─────┐    GND         23
      VP(36)       GND    │     │    22          TXD(1)
      VN(39)       15     │ USB │    1(TXD)      RXD(3)
       34          2      └─────┘    3(RXD)      22
       35          0                 21          19
       32          4                 GND         18
       33          16                19          5
       25          17                18          17
       26          5                 5           16
       27          18                17          4
       14          19                16          0
       12          GND               4           2
       GND         21                0           15
       13          RXD               2           GND
       D2(9)       TXD               15          3V3
       D3(10)      22                GND
       CMD         23                3V3
```

---

### DHT22 (AM2302) Temperature & Humidity Sensor

**Specifications:**
- **Temperature Range:** -40°C to 80°C (±0.5°C accuracy)
- **Humidity Range:** 0-100% RH (±2-5% accuracy)
- **Operating Voltage:** 3.3V - 5V
- **Current:** 1-1.5 mA measuring, <60 µA standby
- **Sampling Rate:** 0.5 Hz (once every 2 seconds)
- **Protocol:** Single-wire digital
- **Response Time:** 6-15 seconds

**Pinout (Left to Right):**
```
   ┌─────────┐
   │  DHT22  │
   │ ┌─────┐ │
   │ │     │ │
   │ └─────┘ │
   └─┬─┬─┬─┬─┘
     1 2 3 4
     │ │ │ │
     │ │ │ └─── NC (Not Connected)
     │ │ └───── GND
     │ └─────── DATA (with 10kΩ pull-up to VCC)
     └───────── VCC (3.3V or 5V)
```

**Wiring:**
1. VCC → ESP32 3.3V pin
2. DATA → ESP32 GPIO15
3. Connect 10kΩ resistor between DATA and VCC (pull-up)
4. GND → ESP32 GND

---

### PIR Motion Sensor (HC-SR501)

**Specifications:**
- **Operating Voltage:** 4.5V - 20V (typically 5V)
- **Current:** <50 µA (idle), ~35 mA (active)
- **Detection Range:** 3-7 meters (adjustable)
- **Detection Angle:** ~110° cone
- **Output:** Digital HIGH (3.3V) when motion detected
- **Trigger Modes:** Repeatable / Non-repeatable
- **Delay Time:** 0.3s - 300s (adjustable potentiometer)

**Pinout:**
```
   ┌───────────────┐
   │   HC-SR501    │
   │  ┌─────────┐  │
   │  │ Fresnel │  │
   │  │  Lens   │  │
   │  └─────────┘  │
   │               │
   │  [Sens] [Time]│ ← Potentiometers
   │               │
   └─┬─────┬─────┬─┘
     │     │     │
    GND   OUT   VCC
     │     │     │
     └─────┼─────┴─── Connections
           │
           └─ TO ESP32 GPIO13
```

**Potentiometer Settings:**
- **Sensitivity (Sens):** Clockwise = more sensitive (longer range)
- **Time Delay:** Clockwise = longer delay before reset

**Recommended Settings:**
- Sensitivity: 50-75% (mid-range)
- Time Delay: Minimum (quick response)
- Jumper: Repeatable trigger mode

---

### 4-Channel 5V Relay Module

**Specifications:**
- **Operating Voltage:** 5V DC
- **Trigger Current:** 15-20 mA per channel
- **Contact Rating:** 10A @ 250VAC, 10A @ 30VDC
- **Relay Type:** Active LOW trigger (LOW = ON, HIGH = OFF)
- **Isolation:** Optocoupler isolated inputs
- **LED Indicators:** Per-channel status LEDs

**Pinout:**
```
   ┌───────────────────────────────┐
   │   4-Channel Relay Module      │
   │                               │
   │  [Relay1] [Relay2] [Relay3] [Relay4]
   │   LED1     LED2     LED3     LED4
   │                               │
   ├─ IN1  IN2  IN3  IN4  GND  VCC ─┤
   │   │    │    │    │    │    │   │
   └───┼────┼────┼────┼────┼────┼───┘
       │    │    │    │    │    │
    GPIO12 14   27   NC  GND  5V
```

**Each Relay Terminal:**
```
   COM ─┐  ┌─ NO (Normally Open)
        │  │
     [RELAY]
        │
        └─ NC (Normally Closed)
```

**Load Connection (Low Voltage DC - SAFE):**
```
   12V DC Power Supply
        (+)
         │
         ├─────────────┐
         │             │
    Load Device    Relay COM
    (LED Strip)        │
         │          Relay NO
         │             │
        (-)            │
         └─────────────┘
```

**⚠️ AC Load Connection (DANGER - Qualified Personnel Only):**
```
   AC 220V/110V Mains
      Live ─────┐
                │
            Relay COM
                │
            Relay NO
                │
         Load (Bulb)
                │
      Neutral ──┘
```

---

## 🔧 Wiring Step-by-Step Instructions

### Step 1: Prepare Materials
- [ ] ESP32 DevKit v1
- [ ] DHT22 sensor + 10kΩ resistor
- [ ] PIR sensor HC-SR501
- [ ] 4-channel relay module
- [ ] Breadboard (830 points recommended)
- [ ] Jumper wires (M-M, M-F)
- [ ] 5V 2A power adapter with barrel jack
- [ ] Multimeter for testing

---

### Step 2: Power Distribution Setup

1. **Connect power rails on breadboard:**
   - Red rail (+) → ESP32 5V pin
   - Blue rail (-) → ESP32 GND pin

2. **Power the ESP32:**
   - Option A: USB cable from computer (programming + power)
   - Option B: 5V adapter to VIN pin (standalone operation)

---

### Step 3: DHT22 Sensor Wiring

```
DHT22       →    Breadboard/ESP32
─────────────────────────────────
Pin 1 (VCC) →    ESP32 3.3V
Pin 2 (DATA)→    ESP32 GPIO15
              └─ 10kΩ resistor to VCC (pull-up)
Pin 3 (NC)  →    Leave unconnected
Pin 4 (GND) →    ESP32 GND
```

**Visual Reference:**
```
      DHT22
   1  2  3  4
   │  │  │  │
   │  │  │  └─> GND rail
   │  │  └───> No connection
   │  └──────> GPIO15 (ESP32)
   │          └─ 10kΩ to 3.3V
   └─────────> 3.3V (ESP32)
```

---

### Step 4: PIR Sensor Wiring

```
PIR HC-SR501  →  ESP32
───────────────────────
VCC           →  5V
OUT           →  GPIO13
GND           →  GND
```

**Jumper Settings on PIR:**
- Set jumper to "H" position (Repeatable trigger mode)
- Adjust sensitivity potentiometer to mid-position
- Set time delay to minimum (fully counter-clockwise)

---

### Step 5: Relay Module Wiring

```
Relay Module  →  ESP32
───────────────────────
VCC           →  5V (from breadboard rail)
GND           →  GND (from breadboard rail)
IN1           →  GPIO12
IN2           →  GPIO14
IN3           →  GPIO27
IN4           →  Not connected
```

**Important Notes:**
- Use separate 5V supply for relays if switching high current loads
- Relay module has built-in optocoupler isolation
- Active LOW logic: GPIO LOW = Relay ON, GPIO HIGH = Relay OFF

---

### Step 6: Buzzer Wiring (Optional)

```
Buzzer    →  ESP32
──────────────────
(+) Red   →  GPIO26
(-) Black →  GND
```

For louder buzzer, use transistor driver circuit:
```
      GPIO26 ──┬─ 1kΩ ─┬─ Base (NPN Transistor)
                       │
                   Collector ─ Buzzer (+)
                       │
                   Emitter ─ GND
                       
    Buzzer (-) ─────── 5V
```

---

### Step 7: Status LED (Built-in)

ESP32 built-in LED on GPIO2 (no wiring needed).

For external LED:
```
GPIO2 ─── 220Ω ─── LED Anode (long leg) ─── Cathode ─── GND
```

---

## 🔌 Power Consumption Calculations

**Component Current Draw:**
```
ESP32 (WiFi active):     ~160 mA
DHT22 (measuring):       ~1.5 mA
PIR sensor (idle):       ~50 µA (0.05 mA)
Relay module (idle):     ~15 mA per channel × 3 = 45 mA
Buzzer (active):         ~30 mA
LED (status):            ~20 mA

Total (all active):      ~257 mA
Peak (with margin):      ~400 mA
```

**Recommended Power Supply:**
- Minimum: 5V @ 500 mA (USB power OK for testing)
- Recommended: 5V @ 2A (for stability and relay coil drive)
- Use regulated power supply (not switching adapters with noise)

---

## 🔍 Voltage Level Reference

| Pin/Component | Logic HIGH | Logic LOW | Notes |
|---------------|------------|-----------|-------|
| ESP32 GPIO    | 3.3V       | 0V        | 5V tolerant inputs |
| DHT22 Data    | 3.3V       | 0V        | 5V compatible |
| PIR Output    | 3.3V       | 0V        | 5V on some models (safe) |
| Relay Input   | 5V         | 0V        | Optoisolated |

---

## ⚠️ Safety Checklist

Before powering on:
- [ ] All connections match the diagram
- [ ] No short circuits between VCC and GND
- [ ] 10kΩ pull-up resistor on DHT22 data line
- [ ] Relay module powered from 5V (not 3.3V)
- [ ] Correct GPIO pin assignments
- [ ] USB cable or power adapter connected (not both)
- [ ] No loose wires touching ESP32 metal shield
- [ ] Initial testing uses DC loads only (no AC mains)

**Multimeter Checks:**
1. Measure ESP32 5V pin: **4.75V - 5.25V** ✓
2. Measure ESP32 3.3V pin: **3.2V - 3.4V** ✓
3. Check continuity GND to GND rail ✓
4. No continuity between VCC and GND ✓

---

## 🧪 Initial Hardware Test Procedure

### Test 1: Power On
1. Connect USB cable (LED on ESP32 should light up)
2. Open Serial Monitor (115200 baud)
3. Watch for boot messages

### Test 2: GPIO Test
Upload test code to blink each GPIO:
```cpp
void setup() {
  pinMode(12, OUTPUT);
  pinMode(14, OUTPUT);
  pinMode(27, OUTPUT);
}

void loop() {
  digitalWrite(12, LOW); delay(500);
  digitalWrite(12, HIGH); delay(500);
  digitalWrite(14, LOW); delay(500);
  digitalWrite(14, HIGH); delay(500);
  digitalWrite(27, LOW); delay(500);
  digitalWrite(27, HIGH); delay(500);
}
```
Expected: Each relay clicks on/off in sequence

### Test 3: Sensor Reading
Upload main code and watch serial output:
```
[SENSOR] T:24.5°C H:55.0% M:0
```

---

## 🛠️ Troubleshooting Wiring Issues

| Problem | Possible Cause | Solution |
|---------|----------------|----------|
| DHT22 returns NaN | Missing pull-up resistor | Add 10kΩ between DATA and VCC |
| PIR always HIGH | Sensitivity too high | Adjust sensitivity pot |
| Relay won't click | Insufficient power | Use 5V 2A supply, check VCC |
| ESP32 resets randomly | Power supply inadequate | Use quality 2A adapter |
| Web server slow | WiFi signal weak | Move closer to router |

---

## 📐 PCB Layout Considerations (Future)

For a permanent installation, consider designing a PCB:

**PCB Requirements:**
- 2-layer board, FR4 material
- Trace width: 0.5mm (signal), 1.5mm (power)
- Ground plane on bottom layer
- Screw terminals for relay connections
- Header pins for ESP32 module
- Mounting holes (M3 size)

**Component Placement:**
- ESP32 in center for antenna clearance
- Sensors on edge connectors
- Relay module far from ESP32 (EMI reduction)
- Power input near relay module

---

## 📦 Enclosure Recommendations

For prototype housing:
- Size: 150mm × 100mm × 50mm (L × W × H)
- Material: ABS plastic or 3D printed PLA
- Ventilation holes for DHT22 sensor
- Cable glands for sensor wiring
- Mounting tabs for wall installation
- Transparent cover for status LED visibility

---

## 🔗 Component Datasheets

- **ESP32:** https://www.espressif.com/sites/default/files/documentation/esp32_datasheet_en.pdf
- **DHT22:** https://www.sparkfun.com/datasheets/Sensors/Temperature/DHT22.pdf
- **HC-SR501:** https://www.mpja.com/download/31227sc.pdf
- **SRD-05VDC-SL-C Relay:** Common 5V relay datasheet

---

This completes the circuit diagram and wiring guide. Always double-check connections before powering on!
