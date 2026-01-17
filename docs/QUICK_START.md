# Quick Start Guide - ESP32 Smart Home Automation

## ⚡ 5-Minute Setup

### Step 1: Install Arduino IDE
1. Download from: https://www.arduino.cc/en/software
2. Install ESP32 board support:
   - File → Preferences
   - Additional Boards Manager URLs: `https://dl.espressif.com/dl/package_esp32_index.json`
   - Tools → Board → Boards Manager → Search "esp32" → Install

### Step 2: Install Required Libraries
1. Tools → Manage Libraries
2. Search and install:
   - "DHT sensor library" by Adafruit
   - "Adafruit Unified Sensor"

### Step 3: Configure WiFi
1. Open `config.h`
2. Change these lines:
```cpp
#define WIFI_SSID     "YourNetworkName"    // Your WiFi name
#define WIFI_PASSWORD "YourPassword"        // Your WiFi password
```

### Step 4: Connect Hardware
Minimum setup (without relays/sensors for initial test):
- ESP32 DevKit v1
- USB cable
- Computer

### Step 5: Upload Code
1. Connect ESP32 via USB
2. Tools → Board → "ESP32 Dev Module"
3. Tools → Port → Select your COM port (Windows) or /dev/ttyUSB0 (Linux)
4. Click Upload button (→)
5. Wait for "Done uploading"

### Step 6: Test
1. Open Serial Monitor (Tools → Serial Monitor)
2. Set baud rate to 115200
3. Watch for WiFi connection
4. Note the IP address shown
5. Open browser: `http://<IP-address>`
6. You should see the web interface!

---

## 🔌 Minimal Wiring (Testing without sensors)

```
ESP32 → Computer USB Cable
```

That's it! The ESP32 will:
- Power from USB
- Connect to WiFi
- Start web server
- Use dummy sensor values

---

## 🧪 Adding Sensors (One at a time)

### Add DHT22 first:
```
DHT22 Pin 1 (VCC)  → ESP32 3.3V
DHT22 Pin 2 (DATA) → ESP32 GPIO15 (+ 10kΩ resistor to VCC)
DHT22 Pin 4 (GND)  → ESP32 GND
```

Upload code again, check serial monitor for real temperature readings.

### Add PIR sensor:
```
PIR VCC → ESP32 5V
PIR OUT → ESP32 GPIO13
PIR GND → ESP32 GND
```

Wave your hand in front of PIR, watch motion detection in web interface.

### Add relay module:
```
Relay VCC → ESP32 5V
Relay GND → ESP32 GND
Relay IN1 → ESP32 GPIO12
```

Click "Light" button in web interface, relay should click.

---

## 🐛 Common Issues

### "WiFi connection failed!"
- Check SSID and password spelling
- Ensure 2.4GHz WiFi (ESP32 doesn't support 5GHz)
- Move closer to router

### "Port not found" or "COM port unavailable"
- Install CP2102 or CH340 USB driver (Google: "ESP32 USB driver")
- Try different USB cable (some are charge-only)
- Check Device Manager (Windows) for COM port number

### "DHT sensor returns NaN"
- Add 10kΩ pull-up resistor on DATA line
- Wait 2 seconds after power-on
- Check wiring (VCC, GND, DATA)

### "Relay doesn't click"
- Verify 5V power supply (measure with multimeter)
- Check GPIO pin number (IN1 → GPIO12)
- Remember: LOW = ON, HIGH = OFF for relays

---

## 📱 Accessing Web Interface

### From same WiFi network:
- Browser: `http://192.168.1.XXX` (replace with your ESP32 IP)

### From phone:
- Connect phone to same WiFi
- Open browser, type ESP32 IP address
- Add to home screen for quick access

### Can't remember IP?
- Check serial monitor - IP shown during boot
- Check router's DHCP client list
- Use IP scanner app (Fing, Advanced IP Scanner)

---

## 🎨 Customization

### Change sensor pins:
Edit in `SmartHomeESP32.ino`:
```cpp
#define DHT_PIN    15  // Change to your pin
#define PIR_PIN    13
#define RELAY1_PIN 12
```

### Change temperature thresholds:
Edit in `config.h`:
```cpp
#define TEMP_THRESHOLD_HIGH   28.0  // Fan turns ON
#define TEMP_THRESHOLD_LOW    25.0  // Fan turns OFF
```

### Change sensor update rate:
Edit in `config.h`:
```cpp
#define SENSOR_READ_INTERVAL  2000  // milliseconds (2000 = 2 seconds)
```

---

## 🔄 Next Steps

1. ✅ Get basic system running (WiFi + web interface)
2. ✅ Add DHT22 sensor (temperature monitoring)
3. ✅ Add PIR sensor (motion detection)
4. ✅ Add relay module (device control)
5. ✅ Test auto mode (motion → light)
6. ✅ Run 24-hour stability test
7. ✅ Add AC loads (ONLY if qualified!)

---

## 📞 Help & Resources

- **Full Documentation:** See [README.md](README.md)
- **Testing Guide:** See [TESTING_STRATEGY.md](TESTING_STRATEGY.md)
- **Circuit Diagram:** See [CIRCUIT_DIAGRAM.md](CIRCUIT_DIAGRAM.md)
- **Interview Prep:** See [INTERVIEW_PREP.md](INTERVIEW_PREP.md)

---

## ⚠️ Safety Reminder

**DO NOT connect AC mains (110V/220V) unless you are qualified!**

For learning/prototyping:
- Use 12V DC LED strips instead of AC bulbs
- Use 12V DC fans instead of AC fans
- Test with low-voltage loads only

---

**You're ready to start! Good luck building your smart home system!** 🏠✨
