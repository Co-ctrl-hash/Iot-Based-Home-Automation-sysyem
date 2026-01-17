# ESP32 Smart Home Hardware Design Guide

## 🎯 Hardware Design Overview

This guide explains the **practical hardware design** for an ESP32-based smart home automation system with a focus on **pin selection logic**, **electrical safety**, and **avoiding common mistakes**.

---

## 📦 Component List

### Core Components
1. **ESP32 DevKit v1** - Main microcontroller
2. **2-Channel Relay Module** - For controlling AC/DC loads
3. **DHT11 Sensor (Optional)** - Temperature and humidity monitoring
4. **5V 2A Power Supply** - System power
5. **Breadboard + Jumper Wires** - For prototyping

---

## 🔌 1. PIN SELECTION LOGIC

### ESP32 Pin Categories

The ESP32 has 34 GPIO pins, but **NOT ALL ARE SAFE TO USE**. Here's why:

#### **Input-Only Pins (DO NOT USE for Relays)**
```
GPIO 34, 35, 36 (VP), 39 (VN)
```
- **Why avoid:** These pins cannot output signals (no digitalWrite support)
- **Can only be used for:** Reading sensors (analog or digital input)
- **Common mistake:** Trying to connect relay to GPIO34 → Won't work!

#### **Strapping Pins (Avoid if Possible)**
```
GPIO 0, 2, 5, 12, 15
```
- **Why avoid:** Used during boot sequence to determine boot mode
- **Problem:** If these pins read wrong voltage during boot, ESP32 won't start
- **Example:** GPIO 0 pulled LOW during boot → ESP32 enters programming mode (won't run your code)
- **When to use:** Only if you add external pull-up/pull-down resistors

#### **Pins Connected to Internal Flash (NEVER USE)**
```
GPIO 6, 7, 8, 9, 10, 11
```
- **Why avoid:** Connected to ESP32's internal flash memory
- **Risk:** Using these can corrupt the flash → Bricked ESP32
- **Rule:** These are OFF-LIMITS for any project

#### **Safe GPIO Pins for General Use**
```
GPIO 13, 14, 16, 17, 18, 19, 21, 22, 23, 25, 26, 27, 32, 33
```
- **These are your go-to pins** for relays, LEDs, sensors, etc.
- No special boot functions, freely available

---

### Pin Selection for This Project

#### **2-Channel Relay Module**

**Selected Pins:**
- Relay 1 IN → **GPIO 12**
- Relay 2 IN → **GPIO 14**

**Why these pins?**

**GPIO 12:**
- ✅ Can output signals (digitalWrite works)
- ✅ Has internal pull-down resistor option
- ⚠️ Is a strapping pin BUT:
  - Used during boot to select flash voltage (3.3V vs 1.8V)
  - **Safe to use** if you ensure it's pulled LOW or floating during boot
  - Our code initializes it as OUTPUT with HIGH (relay OFF) after boot completes
  - No issues in practice for relay control

**GPIO 14:**
- ✅ Safe, general-purpose pin
- ✅ No boot complications
- ✅ Can drive 12mA (enough for relay module optocoupler)
- ✅ First choice for output devices

**Alternative Pin Choices:**
```
Best alternatives if GPIO 12/14 don't work:
- GPIO 13, 27 (completely safe)
- GPIO 16, 17 (no conflicts)
- GPIO 25, 26 (also have DAC if needed later)
```

#### **DHT11 Sensor (Optional)**

**Selected Pin:**
- DHT11 DATA → **GPIO 15**

**Why GPIO 15?**
- ✅ Supports digital I/O
- ✅ Has internal pull-up capability (important for DHT11's open-drain output)
- ⚠️ Is a strapping pin (controls boot message output)
  - If pulled HIGH during boot: Debug messages enabled
  - If pulled LOW during boot: Debug messages disabled
  - **Safe to use:** DHT11 with 10kΩ pull-up keeps it HIGH → Normal operation
- ✅ Commonly used for DHT sensors in ESP32 projects

**Alternative Pin for DHT11:**
```
- GPIO 4, 13, 16, 27 (all work well with DHT sensors)
- Avoid GPIO 34-39 (input-only, DHT library won't work properly)
```

#### **Built-in LED**

**Selected Pin:**
- Status LED → **GPIO 2**

**Why GPIO 2?**
- ✅ Connected to built-in LED on most ESP32 boards
- ⚠️ Strapping pin (affects boot mode if pulled incorrectly)
  - Must be floating or HIGH during normal boot
  - **Safe:** Our code controls it AFTER boot completes
- ✅ Visual feedback without external components

---

### Pin Selection Summary Table

| Pin | Function | Why Chosen | Boot Safe? | Notes |
|-----|----------|------------|------------|-------|
| GPIO 12 | Relay 1 IN | Output capable, widely used | ⚠️ Yes (with care) | Ensure HIGH or floating at boot |
| GPIO 14 | Relay 2 IN | Safe general-purpose GPIO | ✅ Yes | No conflicts, highly recommended |
| GPIO 15 | DHT11 DATA | Pull-up support, digital I/O | ⚠️ Yes | 10kΩ pull-up keeps HIGH at boot |
| GPIO 2 | Status LED | Built-in LED | ⚠️ Yes | Controlled after boot only |

---

## ⚡ 2. ELECTRICAL SAFETY CONSIDERATIONS

### Understanding Relay Modules

#### **What is a Relay?**
```
A relay is an electrically operated SWITCH:

       LOW VOLTAGE SIDE              HIGH VOLTAGE SIDE
       (Safe, ESP32)                 (Dangerous, AC Mains)
       
     ┌────────────┐                 ┌────────────────┐
     │            │                 │                │
ESP32├──GPIO12────>│ COIL          │     CONTACTS   │──> AC Load
     │            │ (Electromagnet) │   (Switch)     │    (Bulb)
     │    GND     │                 │                │
     └────┬───────┘                 └────────────────┘
          │
          └──────────────> GND
          
When ESP32 GPIO goes LOW:
→ Current flows through coil
→ Magnetic field activates
→ Contacts close (switch ON)
→ AC power flows to bulb
```

**Key Point:** The relay provides **electrical isolation** between safe low-voltage (3.3V ESP32) and dangerous high-voltage (110V/220V AC).

---

### Why Relays Are REQUIRED

#### **Direct Connection = DEATH TRAP**

**NEVER EVER do this:**
```
   ❌ WRONG - DEADLY!
   
   ESP32 GPIO ────> AC Bulb ────> AC Mains
   
   Problems:
   1. ESP32 GPIOs output 3.3V / 12mA max
   2. AC devices need 110V/220V and many amps
   3. AC voltage would FRY the ESP32 instantly
   4. Risk of electric shock to user
   5. Fire hazard
```

#### **Relay = Safe Isolation**

**Correct approach:**
```
   ✅ CORRECT - SAFE!
   
   ESP32 GPIO ────> Relay Coil (Low Voltage Side)
                     
                     Relay Contacts (High Voltage Side) ────> AC Bulb
                     
   Benefits:
   1. ESP32 only sees 5V (safe)
   2. Relay contacts handle high voltage (rated for 250V, 10A)
   3. Complete electrical isolation (no path for AC to reach ESP32)
   4. Optocoupler in relay module adds extra isolation
   5. Safe for user and electronics
```

---

### Relay Module Architecture

**Typical 2-Channel Relay Module:**
```
┌─────────────────────────────────────────────────────────────┐
│                   LOW VOLTAGE SIDE (Safe)                   │
│  ┌──────────┐      ┌─────────────┐      ┌──────────────┐   │
│  │  ESP32   │      │ Optocoupler │      │   Driver     │   │
│  │ GPIO12   ├─────>│   (PC817)   ├─────>│  Transistor  │   │
│  │  (3.3V)  │      │             │      │   (BC547)    │   │
│  └──────────┘      └─────────────┘      └──────┬───────┘   │
│                                                 │           │
│                                          ┌──────▼──────┐    │
│                                          │  Relay Coil │    │
│                                          │    (5V)     │    │
│                                          └──────┬──────┘    │
│                                                 │           │
├─────────────────────────────────────────────────┼───────────┤
│              MAGNETIC COUPLING (Air Gap)        │           │
├─────────────────────────────────────────────────┼───────────┤
│                  HIGH VOLTAGE SIDE (Dangerous)  │           │
│                                          ┌──────▼──────┐    │
│                                          │   Contacts  │    │
│    AC Live ──> COM ──────────────────────┤             │    │
│                                          │             │    │
│    Load    <── NO  ──────────────────────┤             │    │
│                                          └─────────────┘    │
└─────────────────────────────────────────────────────────────┘

Key Safety Features:
1. Optocoupler: Light-based isolation (no electrical connection)
2. Air gap: Physical separation between coil and contacts
3. Separate power: 5V for logic, separate for loads
```

---

### Relay Specifications Explained

**Relay Contact Ratings: 10A @ 250VAC**

What this means:
- **10A (Amperes):** Maximum current the contacts can handle
- **250VAC:** Maximum voltage rating

**How to calculate safe load:**
```
Power = Voltage × Current

Example 1: Light Bulb
- Voltage: 220V AC
- Current: 100W bulb ÷ 220V = 0.45A
- Safe? YES (0.45A << 10A)

Example 2: Electric Heater
- Voltage: 220V AC
- Current: 2000W heater ÷ 220V = 9.1A
- Safe? MARGINAL (9.1A is 91% of 10A max)
- Add safety margin: Use relay rated for 15A+ for heaters

Example 3: Air Conditioner
- Voltage: 220V AC
- Current: 3000W AC ÷ 220V = 13.6A
- Safe? NO! (13.6A > 10A)
- Risk: Contacts weld shut, fire hazard
- Solution: Use higher-rated relay or contactor (30A)
```

**Rule of Thumb:** Never exceed **80% of relay rating** for safety margin.

---

### Safety Checklist

#### **Before Connecting AC Loads**

1. **Power Off Everything**
   - ✅ Disconnect ESP32 from USB
   - ✅ Unplug AC load from wall
   - ✅ Switch off circuit breaker if possible

2. **Verify Relay Module**
   - ✅ Check relay rated for your voltage (110V or 220V)
   - ✅ Ensure 10A rating > your load current
   - ✅ Inspect for physical damage

3. **Correct Terminal Connection**
   ```
   COM (Common) → AC Live wire (Hot wire)
   NO (Normally Open) → Load device
   NC (Normally Closed) → Not used (leave empty)
   
   Load device → AC Neutral wire → Back to mains
   ```

4. **Wire Size**
   - ✅ Use 14 AWG or thicker wire for 10A loads
   - ✅ Avoid thin breadboard jumper wires for AC side
   - ✅ Use insulated terminals

5. **Insulation**
   - ✅ Cover all exposed AC connections with heat shrink tube
   - ✅ Use electrical tape on wire splices
   - ✅ Ensure no bare wires can be touched

6. **Enclosure**
   - ✅ Mount relay module in plastic case
   - ✅ Strain relief for all cables
   - ✅ Ventilation holes (relays generate heat)

7. **Fuse Protection**
   - ✅ Add a fuse on AC live wire (rated for load current + 20%)
   - ✅ If 5A load → Use 6A fuse
   - ✅ Fuse BEFORE relay COM terminal

8. **Ground Connection**
   - ✅ If load has ground pin (3-prong), wire it directly to mains ground
   - ✅ Do NOT connect ground through relay
   - ✅ Ground provides safety if device short-circuits

---

### Active-LOW vs Active-HIGH Relay Logic

**Most relay modules are ACTIVE-LOW:**

```
GPIO HIGH (3.3V) → Optocoupler OFF → Transistor OFF → Coil OFF → Relay OPEN (OFF)
GPIO LOW  (0V)   → Optocoupler ON  → Transistor ON  → Coil ON  → Relay CLOSED (ON)
```

**Why Active-LOW is SAFER:**

1. **Default State:**
   - When ESP32 boots, GPIOs default to INPUT mode (floating or pulled HIGH)
   - Floating/HIGH → Relay OFF
   - **Safe:** Devices don't turn on unexpectedly during boot

2. **Power Loss:**
   - If ESP32 crashes or loses power, GPIO goes to undefined state
   - Relay module's pull-up resistors keep input HIGH
   - Relay turns OFF → Devices turn OFF
   - **Safe:** No devices left running during fault

3. **Code:**
   ```cpp
   // Initialize relay to OFF
   pinMode(RELAY_PIN, OUTPUT);
   digitalWrite(RELAY_PIN, HIGH);  // Relay OFF (safe default)
   
   // Turn ON (only when explicitly commanded)
   digitalWrite(RELAY_PIN, LOW);   // Relay ON
   ```

**If your relay module is Active-HIGH** (less common):
- Check datasheet or test with multimeter
- Verify logic: GPIO LOW = Relay OFF, GPIO HIGH = Relay ON
- Adjust code accordingly

---

## 🌡️ 3. DHT11 SENSOR (Optional Component)

### DHT11 vs DHT22 Comparison

| Feature | DHT11 | DHT22 (Recommended) |
|---------|-------|---------------------|
| Temperature Range | 0°C to 50°C | -40°C to 80°C |
| Temperature Accuracy | ±2°C | ±0.5°C |
| Humidity Range | 20% to 80% | 0% to 100% |
| Humidity Accuracy | ±5% | ±2-5% |
| Sampling Rate | 1 Hz (1 second) | 0.5 Hz (2 seconds) |
| Cost | ~$2 | ~$5 |
| Use Case | Budget projects, indoor only | Professional, wide range |

**Recommendation:** Use DHT22 for this project (used in main code) for better accuracy and range.

### DHT11 Pin Configuration

**DHT11 Pinout (4 pins):**
```
   ┌─────────┐
   │  DHT11  │
   │ ┌─────┐ │
   │ │ //  │ │ ← Vent holes
   │ └─────┘ │
   └─┬─┬─┬─┬─┘
     1 2 3 4
```

**Pin Connections:**
```
Pin 1: VCC  → ESP32 3.3V (or 5V, both work)
Pin 2: DATA → ESP32 GPIO 15 + 10kΩ pull-up to VCC
Pin 3: NC   → No connection
Pin 4: GND  → ESP32 GND
```

### Pull-up Resistor Requirement

**Why 10kΩ pull-up is REQUIRED:**

DHT11 uses an **open-drain output:**
```
Normal Digital Output:          Open-Drain Output (DHT11):
                                
HIGH: Pin drives to 3.3V        HIGH: Pin releases (floating)
LOW:  Pin drives to 0V          LOW:  Pin pulls to 0V

┌─────────┐                     ┌─────────┐
│         │                     │         │
│  MCU    ├─> 3.3V or 0V        │  DHT11  ├─> 0V or FLOATING
│         │                     │         │
└─────────┘                     └─────────┘
                                      │
                                 10kΩ Pull-up
                                      │
                                    3.3V
```

**Without pull-up:**
- When DHT11 releases the line (tries to send HIGH)
- Pin floats (undefined voltage, could read as 0 or 1 randomly)
- ESP32 reads garbage data
- Communication fails

**With pull-up:**
- When DHT11 releases the line
- 10kΩ resistor pulls pin to 3.3V (clean HIGH)
- When DHT11 pulls LOW, it overrides the pull-up (strong LOW)
- Clean digital signal

**Pull-up Resistor Value:**
- Too small (e.g., 1kΩ): DHT11 can't pull line LOW (too much current)
- Too large (e.g., 100kΩ): Slow rise time, signal distortion
- **Optimal: 4.7kΩ to 10kΩ** (10kΩ is standard)

---

## 🔴 4. COMMON HARDWARE MISTAKES TO AVOID

### Mistake #1: Wrong Pin Selection

**Problem:**
```cpp
#define RELAY_PIN 34  // ❌ WRONG!

void setup() {
  pinMode(RELAY_PIN, OUTPUT);    // Compiles but won't work
  digitalWrite(RELAY_PIN, LOW);  // No output, relay stays off
}
```

**Why it fails:**
- GPIO 34 is **INPUT-ONLY**
- digitalWrite has no effect
- Relay never activates

**Solution:**
```cpp
#define RELAY_PIN 14  // ✅ CORRECT!
// Use safe output pins: 12, 13, 14, 16, 17, 25, 26, 27, 32, 33
```

---

### Mistake #2: Forgetting Pull-up Resistor on DHT11

**Problem:**
```
DHT11 DATA pin → ESP32 GPIO 15 (no resistor)

Result:
- Random temperature readings
- NaN (Not a Number) errors
- Intermittent failures
```

**Solution:**
```
DHT11 DATA pin → ESP32 GPIO 15
                  └──── 10kΩ resistor ──── 3.3V

OR use internal pull-up (less reliable):
pinMode(DHT_PIN, INPUT_PULLUP);  // 45kΩ weak pull-up
```

---

### Mistake #3: Insufficient Power Supply

**Problem:**
```
Components:
- ESP32: 160 mA (WiFi active)
- DHT11: 2 mA
- 2× Relay coils: 30 mA each
Total: ~220 mA

Power supply: USB (500 mA limit) ✅ Seems OK

BUT:
- Relay activation causes current spike (100 mA for 50ms)
- WiFi transmit peak: 240 mA
- Total peak: 500+ mA → Brownout!
```

**Symptoms:**
- ESP32 resets when relay activates
- "Brownout detector was triggered" in serial monitor
- Intermittent WiFi disconnections

**Solution:**
```
Use 5V 2A power supply:
- Provides 2000 mA capacity
- Handles current spikes easily
- Connect to ESP32 VIN pin (not USB)
- Add 100µF capacitor near ESP32 for filtering
```

---

### Mistake #4: Mixing 3.3V and 5V Logic Incorrectly

**Problem:**
```
Relay module expects 5V input logic:
- HIGH = 5V → Relay ON
- LOW  = 0V → Relay OFF

ESP32 outputs 3.3V:
- HIGH = 3.3V
- LOW  = 0V

What happens?
- ESP32 HIGH (3.3V) might not be recognized as HIGH by 5V relay module
- Relay doesn't activate reliably
```

**Solution:**
Most relay modules are **3.3V tolerant** (work with ESP32 3.3V logic).

**Check compatibility:**
1. Relay module datasheet: Input threshold voltage
2. If threshold is < 2V, ESP32's 3.3V will work
3. If threshold is > 3.5V, need level shifter:
   ```
   ESP32 GPIO → 3.3V to 5V Level Shifter → Relay IN
   ```

**Verify with multimeter:**
- ESP32 GPIO HIGH: Should read ~3.3V
- Relay module should have VCC connected to 5V, NOT 3.3V
- Relay coil needs 5V to operate (module has onboard regulator)

---

### Mistake #5: AC Wiring Errors

**Deadly Mistake #1: Reversing Live and Neutral**
```
❌ WRONG:
AC Neutral → Relay COM → Relay NO → Device → AC Live

Problem:
- Device is OFF, but live wire still connected to device
- Touching device = ELECTRIC SHOCK even when "off"
- Switch (relay) on wrong wire
```

```
✅ CORRECT:
AC Live → Relay COM → Relay NO → Device → AC Neutral

Safety:
- When relay is OFF, device is completely disconnected from live wire
- Touching device when off = Safe (no voltage)
- Switch (relay) on correct wire
```

**Deadly Mistake #2: No Fuse Protection**
```
If relay contacts weld shut (failure mode):
→ Device stays ON forever
→ Potential fire hazard

Solution:
Add fuse BEFORE relay:
AC Live → Fuse (rated for load) → Relay COM → Device
```

**Deadly Mistake #3: No Ground Wire**
```
3-pin device (e.g., metal appliance):
- Live, Neutral, Ground

If you only connect Live and Neutral:
- Device works normally
- BUT: Internal short circuit → Metal case becomes LIVE
- Touching case = ELECTRIC SHOCK

Solution:
Always connect ground wire:
- Ground wire does NOT go through relay
- Connect directly: Device Ground → AC Mains Ground
```

---

### Mistake #6: Not Testing Relay Logic

**Problem:**
```cpp
// Assumed Active-HIGH, but module is Active-LOW
digitalWrite(RELAY_PIN, HIGH);  // Think: Turn ON
// Actually: Relay turns OFF

digitalWrite(RELAY_PIN, LOW);   // Think: Turn OFF  
// Actually: Relay turns ON
```

**Solution:**
```cpp
// Always test first
void setup() {
  pinMode(RELAY_PIN, OUTPUT);
  
  Serial.println("Testing relay...");
  
  digitalWrite(RELAY_PIN, HIGH);
  delay(2000);
  Serial.println("GPIO HIGH - Is relay ON or OFF? Check visually");
  
  digitalWrite(RELAY_PIN, LOW);
  delay(2000);
  Serial.println("GPIO LOW - Is relay ON or OFF? Check visually");
}
```

Listen for relay click and observe LED indicator on relay module.

---

### Mistake #7: Ignoring Heat Dissipation

**Problem:**
- Relays switching heavy loads generate heat
- Relay contacts can reach 60-80°C
- Enclosed space → Heat buildup → Relay failure

**Solution:**
```
1. Ventilation: Holes in enclosure for airflow
2. Spacing: Keep relays 2cm apart (not touching)
3. Heat sinks: For relays switching >5A loads
4. Wire gauge: Use thicker wires (lower resistance = less heat)
5. Derating: If ambient temp is high, use relay rated for higher current
```

---

### Mistake #8: No Back-EMF Protection

**Problem:**
Inductive loads (motors, fans, solenoids) generate **back-EMF:**
```
When relay turns OFF inductive load:
→ Collapsing magnetic field
→ Voltage spike (can be 100V+)
→ Arcing across relay contacts
→ Contacts degrade quickly
```

**Solution:**
Add **snubber circuit** or **flyback diode** across load:
```
For DC inductive load (motor):
  
  Relay NO ──────┐
                 │
              Motor
                 │
             ┌───┴───┐
             │ Diode │ (1N4007)
             │ ──>│  │
             └───┬───┘
                 │
  Ground ────────┘

Diode shorts back-EMF spike, protects relay
```

---

## 📋 5. RECOMMENDED WIRING DIAGRAM

### Complete Prototype Setup

```
┌─────────────────────────────────────────────────────────────────┐
│                    SAFE LOW-VOLTAGE PROTOTYPE                   │
│                     (NO AC MAINS - LEARNING)                    │
└─────────────────────────────────────────────────────────────────┘

Power Supply (5V 2A)
       │
   ┌───┴────┐
   │  5V    │──────────────────┬──────────────────┬────────────┐
   │  GND   │──────────┐       │                  │            │
   └────────┘          │       │                  │            │
                       │       │                  │            │
                       │       │                  │            │
   ┌───────────────────┼───────┼──────────────────┼────────────┼───┐
   │ ESP32 DevKit      │       │                  │            │   │
   │                   │       │                  │            │   │
   │ VIN ──────────────┘       │                  │            │   │
   │ GND ──────────────────────┤                  │            │   │
   │                           │                  │            │   │
   │ GPIO12 ───────────────────┼──────────────────┤            │   │
   │ GPIO14 ───────────────────┼──────────────┐   │            │   │
   │ GPIO15 ───────────────────┼──────┐       │   │            │   │
   │                           │      │       │   │            │   │
   └───────────────────────────┼──────┼───────┼───┼────────────┼───┘
                               │      │       │   │            │
                               │      │       │   │            │
   ┌───────────────────────────┼──────┼───────┼───┼────────────┼───┐
   │ 2-CH Relay Module         │      │       │   │            │   │
   │                           │      │       │   │            │   │
   │ VCC ──────────────────────┘      │       │   │            │   │
   │ GND ─────────────────────────────┤       │   │            │   │
   │ IN1 ─────────────────────────────┼───────┘   │            │   │
   │ IN2 ─────────────────────────────┼───────────┘            │   │
   │                                  │                        │   │
   │ Relay 1 COM ─────────────────────┼────────────────────────┤   │
   │ Relay 1 NO ──────────────────────┼──────────┐             │   │
   │                                  │          │             │   │
   │ Relay 2 COM ─────────────────────┼──────────┼─────────────┘   │
   │ Relay 2 NO ──────────────────────┼──────────┼─────────┐       │
   │                                  │          │         │       │
   └──────────────────────────────────┼──────────┼─────────┼───────┘
                                      │          │         │
                   12V DC Supply      │          │         │
                   (For Safe Testing) │          │         │
                        │              │          │         │
                    ┌───┴────┐         │          │         │
                    │  12V+  │─────────┘          │         │
                    │  12V-  │────────────────────┤         │
                    └────────┘                    │         │
                                                  │         │
                                        ┌─────────┴─────┐   │
                                        │  12V LED Strip│   │
                                        │  (Load 1)     │   │
                                        └─────────┬─────┘   │
                                                  │         │
                                        ┌─────────┴─────┐   │
                                        │  12V DC Fan   │   │
                                        │  (Load 2)     │   │
                                        └───────────────┘   │
                                                            │
   ┌────────────────────────────────────────────────────────┼───┐
   │ DHT11 Sensor (Optional)                                │   │
   │                                                         │   │
   │ VCC ────────────────────────────────────────────────────┘   │
   │ DATA ───────────────────────────┐                           │
   │ GND ────────────────────────────┼───────────────────────────┤
   │                                 │                           │
   └─────────────────────────────────┼───────────────────────────┘
                                     │
                              10kΩ Resistor
                                     │
                                    3.3V
```

**⚠️ IMPORTANT: This uses 12V DC loads (safe for learning). DO NOT use AC mains until you fully understand electrical safety!**

---

## ✅ 6. HARDWARE TESTING PROCEDURE

### Step 1: Visual Inspection (BEFORE POWER)
- [ ] All connections match diagram
- [ ] No short circuits (VCC to GND)
- [ ] Wires firmly connected (no loose ends)
- [ ] Correct pin numbers (GPIO 12, 14, 15)

### Step 2: Multimeter Checks (POWER OFF)
- [ ] Continuity test: GND to GND rail (should beep)
- [ ] Resistance test: VCC to GND (should be >1 MΩ, no short)
- [ ] No connection between ESP32 and relay AC side

### Step 3: Power Supply Test (ESP32 ONLY)
- [ ] Connect only ESP32 to power
- [ ] Measure VIN: 4.75-5.25V ✓
- [ ] Measure 3.3V pin: 3.2-3.4V ✓
- [ ] Built-in LED blinks (if code uploaded)

### Step 4: Relay Module Test (NO LOAD)
- [ ] Connect relay module to ESP32
- [ ] Power on system
- [ ] Upload test code:
   ```cpp
   digitalWrite(RELAY1_PIN, LOW);  // Relay ON
   delay(2000);
   digitalWrite(RELAY1_PIN, HIGH); // Relay OFF
   ```
- [ ] Listen for audible click
- [ ] Observe relay LED indicator
- [ ] Measure continuity: COM-NO closed when ON, open when OFF

### Step 5: DHT11 Sensor Test
- [ ] Connect DHT11 with 10kΩ pull-up
- [ ] Upload DHT test code
- [ ] Serial monitor should show:
   ```
   Temperature: 25.0°C
   Humidity: 60.0%
   ```
- [ ] If NaN appears: Check pull-up resistor

### Step 6: Load Test (12V DC ONLY)
- [ ] Connect 12V LED strip to Relay 1
- [ ] Turn relay ON via code
- [ ] LED strip should light up
- [ ] Turn relay OFF
- [ ] LED strip should turn off
- [ ] Repeat for Relay 2 with fan

### Step 7: Complete System Test
- [ ] Upload full smart home code
- [ ] Connect to WiFi
- [ ] Access web interface
- [ ] Toggle each relay from browser
- [ ] Verify sensor readings update every 2 seconds
- [ ] Test auto mode (if motion sensor added)

---

## 📚 7. SUMMARY & BEST PRACTICES

### Pin Selection Quick Reference
✅ **Safe for Relays:** GPIO 12, 13, 14, 16, 17, 25, 26, 27, 32, 33  
✅ **Safe for DHT11:** GPIO 4, 13, 15, 16, 27  
❌ **Never Use:** GPIO 6, 7, 8, 9, 10, 11 (flash pins)  
❌ **Avoid Output:** GPIO 34, 35, 36, 39 (input-only)  

### Electrical Safety Essentials
1. **Isolation:** Always use relays for AC loads (never direct connection)
2. **Ratings:** Ensure relay rated for voltage and current of load
3. **Fusing:** Add fuse on AC live wire
4. **Grounding:** Connect ground wire for metal devices
5. **Testing:** Test with 12V DC loads before attempting AC

### Hardware Design Principles
1. **Default-safe:** Relays OFF on boot/crash (active-LOW logic)
2. **Power budget:** Calculate total current, add 50% margin
3. **Pull-ups:** 10kΩ for DHT sensors (required)
4. **Isolation:** Keep low-voltage and high-voltage sides physically separated
5. **Documentation:** Label all connections, keep schematic updated

### Common Mistakes Recap
❌ Using input-only pins (34-39) for output  
❌ Forgetting pull-up resistor on DHT  
❌ Insufficient power supply  
❌ Mixing up AC live and neutral  
❌ No fuse protection  
❌ Not testing relay logic polarity  
❌ Ignoring heat dissipation  

---

## 🎓 For Students & Beginners

**Master these concepts:**
1. **Pin capabilities:** Not all GPIOs are equal (input-only, strapping, safe)
2. **Relay operation:** Electromagnetic switch with electrical isolation
3. **Open-drain vs. push-pull:** Why DHT needs pull-up resistor
4. **Active-LOW vs. Active-HIGH:** Understanding logic polarity
5. **Power management:** Current calculation and supply selection
6. **Electrical safety:** Live/neutral/ground, fusing, insulation

**Build progression:**
1. Start with LED blink (learn GPIO)
2. Add relay with LED load (learn switching)
3. Add DHT sensor (learn data acquisition)
4. Add web server (learn networking)
5. Only then consider AC loads (with supervision)

**When in doubt:**
- Read datasheets
- Use multimeter to verify
- Test incrementally (one component at a time)
- Ask for help before connecting AC mains
- Safety first, always

---

This hardware design guide provides the foundation for building a safe, reliable ESP32 smart home system. Follow these principles, avoid common mistakes, and you'll have a professional-quality project ready for demonstration and interviews!
