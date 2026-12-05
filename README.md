<p align="center">
  <img src="https://img.shields.io/badge/EX20-v2.2.0-blue?style=for-the-badge" alt="version"/>
  <img src="https://img.shields.io/badge/platforms-5-green?style=for-the-badge" alt="platforms"/>
  <a href="LICENSE"><img src="https://img.shields.io/badge/License-All%20Rights%20Reserved-red?style=for-the-badge" alt="license"/></a>
</p>

<h1 align="center">📡 EX20</h1>
<h3 align="center">Universal Multi-Board Serial Communication Library</h3>

<p align="center">
  <b>Xiao RP2040 · ESP32 · ESP8266 · Arduino · Laptop</b>
</p>

<p align="center">
  <a href="https://github.com/Vikalp-Sharma">
    <img src="https://img.shields.io/badge/Made%20by-Vikalp--Sharma-purple?style=flat-square&logo=github" alt="author"/>
  </a>
</p>

---

> **EX20** is a type-aware serial communication library that lets your microcontrollers talk to each other and to your laptop. Data types (`string`, `int`, `float`, `bool`) are automatically detected and preserved.

## 🔌 Supported Boards

| # | Board | Type |
|---|-------|------|
| 1 | **Seeed Xiao RP2040** | Controller |
| 2 | **ESP32 / ESP32-S2 / ESP32-S3** | Controller |
| 3 | **ESP8266 / NodeMCU / ESP-01S** | Controller |
| 4 | **Arduino Uno / Mega / Nano** | Controller |
| 5 | **Laptop (Windows / Mac / Linux)** | Python — `pip install EX20` |

---

## 📦 Installation

### Arduino Library

1. Download or clone this repository:
   ```bash
   git clone https://github.com/Vikalp-Sharma/EX20.git
   ```

2. Copy the folder into your Arduino libraries directory:
   ```
   ~/Documents/Arduino/libraries/EX20/
   ```
   The folder should contain:
   ```
   EX20/
   ├── library.properties
   ├── keywords.txt
   ├── src/
   │   ├── EX20.h
   │   └── EX20.cpp
   └── examples/
       ├── basic_send_recv/
       ├── controller_to_controller/
       └── controller_to_laptop/
   ```

3. Restart the Arduino IDE.

4. Go to **File → Examples → EX20** to load example sketches.

### Laptop (Python)

To communicate with your board from a PC, install the companion Python package:

```bash
pip install ex20==2.2.0
```

---

## 🚀 Arduino API

### Configure Board & Pins

```cpp
#include <EX20.h>

void setup() {
    Serial.begin(115200);

    // Pick your board and set RX/TX pins:
    EX20.setController(EX20_XIAO, 1, 0);       // Xiao RP2040 UART0 (D7=1, D6=0; (7, 6) also accepted)
    EX20.setController(EX20_ESP32, 16, 17);     // ESP32 (UART0 pins 1/3 and pin 12 reserved)
    EX20.setController(EX20_ESP8266, 13, 12);   // ESP8266 / NodeMCU safe SoftwareSerial pins
    EX20.setController(EX20_ARDUINO, 2, 3);     // Arduino Uno / Nano (pins 0/1 reserved for USB)

    // Or auto-detect your board:
    // EX20.setController(EX20_AUTO, rx, tx);

    // Or don't call setController at all — defaults are used.
}
```

> ⚠️ **Pin Validation:** If you pass an invalid pin for your board, EX20 prints an error to Serial and `setController()` returns `false`.

### Send Data

```cpp
EX20.send("Hello");       // → string
EX20.send(42);            // → int
EX20.send(3.14);          // → float
EX20.send(true);          // → bool
```

Type is automatically detected. No need to specify.

### Receive Data

```cpp
// From another controller (via RX/TX wires):
String data = EX20.recv(CONT);

// From laptop (via USB serial):
String data = EX20.recv(LAPTOP);
```

### Check Data Availability

```cpp
if (EX20.check(CONT) == 1) {     // 1 = data waiting, 2 = nothing
    String data = EX20.recv(CONT);
}

if (EX20.check(LAPTOP) == 1) {
    String cmd = EX20.recv(LAPTOP);
}
```

### Get Last Received Type

```cpp
int type = EX20.lastType();
// EX20_STR, EX20_INT, EX20_FLOAT, or EX20_BOOL
```

---

## 🐍 Laptop (Python) API

Install: **`pip install EX20`**

```python
from ex20 import EX20

# Connect to your board
comm = EX20("COM3")           # Windows
# comm = EX20("/dev/ttyUSB0") # Linux
# comm = EX20("/dev/cu.usbserial-1420") # macOS

# Send (type auto-detected)
comm.send("Hello")            # → string
comm.send(123)                # → integer
comm.send(3.14)               # → float
comm.send(True)               # → boolean

# Receive (returns native Python type)
data = comm.recv()
print(data, type(data))

# Check if data is available
if comm.check():
    data = comm.recv()

# Type of last received message
print(comm.last_type)         # 'str', 'int', 'float', 'bool'

# Close
comm.close()
```

### Context Manager
```python
with EX20("COM3") as comm:
    comm.send("Hello!")
    print(comm.recv())
# Port closes automatically
```

---

## 📌 Valid Pins Per Board

<details>
<summary><b>Xiao RP2040</b></summary>

| Pins | Notes |
|------|-------|
| `0, 1, 2, 3, 4` | D0–D4 |
| `6, 7` | D6/GPIO 0 (TX), D7/GPIO 1 (RX) — **default** |
| `26, 27, 28, 29` | A0–A3 |

</details>

<details>
<summary><b>ESP32</b></summary>

| Valid GPIOs |
|-------------|
| `1, 2, 3, 4, 5, 12, 13, 14, 15, 16, 17, 18, 19, 21, 22, 23, 25, 26, 27, 32, 33` |
| Default: **RX=16, TX=17** |

</details>

<details>
<summary><b>ESP8266 / NodeMCU</b></summary>

| Valid GPIOs |
|-------------|
| `0, 1, 2, 3, 4, 5, 12, 13, 14, 15` |
| Default: **RX=13, TX=12** |

</details>

<details>
<summary><b>Arduino Uno / Nano</b></summary>

| Valid Pins |
|------------|
| `0–13` (uses SoftwareSerial) |
| Default: **RX=2, TX=3** |

</details>

<details>
<summary><b>Arduino Mega</b></summary>

| Valid Pins |
|------------|
| `0–53` (uses hardware Serial1) |

</details>

---

## 🔧 Wire Protocol

```
TAG:HEX_PAYLOAD\n
```

| Tag | Type | Example | On The Wire |
|-----|------|---------|-------------|
| `S:` | String | `"Hi"` | `S:4869\n` |
| `I:` | Integer | `42` | `I:3432\n` |
| `F:` | Float | `3.14` | `F:332E3134\n` |
| `B:` | Boolean | `true` | `B:74727565\n` |

Each character → 2 uppercase hex digits (ASCII code).

---

## 💡 Examples

### Controller ↔ Controller

**Board A** (sender):
```cpp
#include <EX20.h>

void setup() {
    EX20.setController(EX20_ESP32, 16, 17);
}

void loop() {
    EX20.send("Hello from A!");
    EX20.send(millis());
    delay(2000);
}
```

**Board B** (receiver):
```cpp
#include <EX20.h>

void setup() {
    Serial.begin(115200);
    EX20.setController(EX20_XIAO, 1, 0);
}

void loop() {
    if (EX20.check(CONT) == 1) {
        String data = EX20.recv(CONT);
        Serial.println(data);
    }
}
```

**Wiring:**
```
Board A TX ──► Board B RX
Board A RX ◄── Board B TX
       GND ─── GND (common ground!)
```

### Controller ↔ Laptop

**Board:**
```cpp
#include <EX20.h>

void setup() { Serial.begin(115200); }

void loop() {
    if (EX20.check(LAPTOP) == 1) {
        String cmd = EX20.recv(LAPTOP);
        if (cmd == "PING") EX20.send("PONG");
    }
}
```

**Laptop** (`pip install EX20`):
```python
from ex20 import EX20

comm = EX20("COM3")
comm.send("PING")
print(comm.recv())  # → "PONG"
comm.close()
```

---

## ⚙️ Changing Baud Rate

**Arduino** — put `#define` BEFORE the include:
```cpp
#define EX20_BAUD 19200
#include <EX20.h>
```

**Python:**
```python
comm = EX20("COM3", baud=19200)
```

> By default, `EX20_BAUD` is `9600` (controller UART) and `EX20_LAPTOP_BAUD` is `115200` (USB Serial). Defining `#define EX20_BAUD 19200` before `#include <EX20.h>` updates both unless `EX20_LAPTOP_BAUD` is overridden separately!

---

## 📄 License

Copyright (c) 2026 Vikalp Sharma. **All Rights Reserved.**  
Strict No-Copy Proprietary License — copying, redistribution, modification, or derivative use is strictly prohibited without prior written permission. See [`LICENSE`](LICENSE).

---

<p align="center">
  <b>Made with ❤️ by <a href="https://github.com/Vikalp-Sharma">Vikalp-Sharma</a></b><br/>
  <sub>github.com/Vikalp-Sharma</sub>
</p>
