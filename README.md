<div align="center">

<p>
  <img src="https://img.shields.io/badge/EX20-v2.2.0-blue?style=for-the-badge" alt="version"/>
  <img src="https://img.shields.io/badge/Platforms-5%20Boards%20%2B%20PC-green?style=for-the-badge" alt="platforms"/>
  <img src="https://img.shields.io/badge/Protocol-Hex%20Framed%20UART-8A2BE2?style=for-the-badge" alt="protocol"/>
  <a href="LICENSE"><img src="https://img.shields.io/badge/License-All%20Rights%20Reserved-red?style=for-the-badge" alt="license"/></a>
</p>

# 📡 EX20

**Universal Multi-Board Type-Aware Serial Communication Library**  
*XIAO RP2040 · ESP32 · ESP8266 · Arduino Uno / Mega / Nano · Laptop Python*

[TL;DR](#tldr) • [Supported Boards](#supported-boards) • [Wire Protocol](#architecture--wire-protocol) • [Arduino API](#arduino-api) • [Valid Pins](#valid-pins-per-board) • [Examples](#examples) • [License](#license)

</div>

---

## TL;DR

**EX20** lets microcontrollers and PCs exchange typed values (`String`, `int`, `unsigned long`, `float`, `bool`) over UART or USB Serial without writing custom packet parsers.

- **Auto-typed hex framing**: Encodes payloads as `TAG:HEX_PAYLOAD\n` (`S:`, `I:`, `F:`, `B:`), eliminating delimiter collisions while tracking `lastType()`.
- **Safety-first board validation**: Auto-detects board architecture (`EX20_AUTO`), enforces safe RX/TX GPIOs (excluding USB UART0 & flash strapping pins), bounds incoming frames (`EX20_MAX_FRAME_LEN = 512`), and enforces timeouts (`EX20_RECV_TIMEOUT_MS = 1000`).
- **Dual-channel routing**: Send to `CONT` (board UART), `LAPTOP` (USB Serial @ `EX20_LAPTOP_BAUD = 115200`), or `BOTH`.

---

## Supported Boards

| # | Platform | UART Transport | Default Controller Pins |
| :---: | :--- | :--- | :--- |
| 1 | **Seeed XIAO RP2040** | Hardware `Serial1` (`UART0`) | `RX = 1` (`D7`), `TX = 0` (`D6`) |
| 2 | **ESP32 / ESP32-S2 / ESP32-S3** | Hardware `Serial1` | `RX = 16`, `TX = 17` |
| 3 | **ESP8266 / NodeMCU / Wemos D1** | `SoftwareSerial` | `RX = 13`, `TX = 12` |
| 4 | **Arduino Uno / Nano** | `SoftwareSerial` | `RX = 2`, `TX = 3` |
| 5 | **Arduino Mega** | Hardware `Serial1` | `RX = 19`, `TX = 18` |
| 6 | **Laptop (Windows / macOS / Linux)** | USB CDC via `ex20` Python pkg | USB port (`COM3`, `/dev/ttyUSB0`, `/dev/ttyACM0`) |

---

## Architecture & Wire Protocol

```mermaid
flowchart LR
    AppA["Controller / Laptop App"] -->|"send(value, dest)"| Enc["Type Detector + Hex Frame (S:/I:/F:/B: + \\n)"]
    Enc -->|"dest = CONT / BOTH"| UART["UART TX -> RX Link (EX20_BAUD = 9600)"]
    Enc -->|"dest = LAPTOP / BOTH"| USB["USB CDC Serial (EX20_LAPTOP_BAUD = 115200)"]
    UART --> Recv["Bounded Hex Decoder + lastType()"]
    USB --> Recv
```

| Tag | Type | Example Value | Wire Frame |
| :---: | :--- | :--- | :--- |
| `S:` | String | `"Hi"` | `S:4869\n` |
| `I:` | Integer (`int`, `unsigned`, `long`) | `42` | `I:3432\n` |
| `F:` | Float / Double | `3.14` | `F:332E3134\n` |
| `B:` | Boolean | `true` | `B:74727565\n` |

Each ASCII payload character is encoded as two uppercase hex digits.

---

## Installation

### Arduino Library

```bash
git clone https://github.com/Vikalp-Sharma/EX20.git
```

Copy `EX20/` into `~/Documents/Arduino/libraries/EX20/` and restart Arduino IDE (**File → Examples → EX20**).

### Laptop Companion (Python)

```bash
pip install ex20==2.2.0
```

---

## Arduino API

### Configure Board & Pins

```cpp
#include <EX20.h>

void setup() {
    Serial.begin(115200);

    // Explicitly pick board + safe RX/TX pins:
    EX20.setController(EX20_XIAO, 1, 0);       // XIAO RP2040 UART0 (aliases 7/6 -> 1/0 also accepted)
    EX20.setController(EX20_ESP32, 16, 17);     // ESP32 (excludes UART0 1/3 & strapping pin 12)
    EX20.setController(EX20_ESP8266, 13, 12);   // ESP8266 safe SoftwareSerial GPIOs
    EX20.setController(EX20_ARDUINO, 2, 3);     // Uno / Nano (pins 0/1 reserved for USB)

    // Or auto-detect board at compile time:
    // EX20.setController(EX20_AUTO, rx, tx);
}
```

> `setController()` validates pins against the active board's safe map and initializes the UART immediately, returning `false` on invalid pin configurations.

### Send, Poll & Receive

```cpp
// Auto-typed sending (default dest = BOTH; also accepts CONT or LAPTOP)
EX20.send("Hello");
EX20.send(42);
EX20.send(millis());
EX20.send(3.14);
EX20.send(true);

// Non-blocking readiness check (1 = frame waiting, 2 = empty)
if (EX20.check(CONT) == 1) {
    String msg = EX20.recv(CONT);
    int kind = EX20.lastType(); // EX20_STR, EX20_INT, EX20_FLOAT, or EX20_BOOL
}

if (EX20.check(LAPTOP) == 1) {
    String cmd = EX20.recv(LAPTOP);
}
```

### Python (`Laptop`) Quick Usage

```python
from ex20 import EX20

with EX20("COM3") as comm:       # or "/dev/ttyACM0" on Linux, "/dev/cu.usbserial-*" on macOS
    comm.send("PING")
    if comm.check():
        reply = comm.recv()      # Native str / int / float / bool
        print(reply, comm.last_type)
```

---

## Valid Pins Per Board

All pin lists below reflect runtime checks enforced inside [`src/EX20.h`](src/EX20.h) and [`src/EX20.cpp`](src/EX20.cpp):

| Board | Safe Bidirectional RX/TX Pins | RX-Only Pins | Excluded / Default |
| :--- | :--- | :--- | :--- |
| **XIAO RP2040** | `RX: 1, 29` · `TX: 0, 28` *(header `7/6` mapped cleanly to `1/0`)* | — | Default **RX=1, TX=0** |
| **ESP32** | `2, 4, 5, 13, 14, 15, 16, 17, 18, 19, 21, 22, 23, 25, 26, 27, 32, 33` | `34, 35, 36, 39` | UART0 `1, 3` & flash pin `12` excluded · Default **RX=16, TX=17** |
| **ESP8266** | `4, 5, 12, 13, 14` | — | Boot/UART0 `0, 1, 2, 3, 15` excluded · Default **RX=13, TX=12** |
| **Arduino Uno / Nano** | `2–13` (`SoftwareSerial`) | — | USB UART0 `0, 1` excluded · Default **RX=2, TX=3** |
| **Arduino Mega** | `2–53` (`Serial1`) | — | USB UART0 `0, 1` excluded |

---

## Configuration Macros

Define any override **before** `#include <EX20.h>`:

| Macro | Default | Purpose |
| :--- | :--- | :--- |
| `EX20_BAUD` | `9600` | Inter-controller UART baud rate (`CONT`) |
| `EX20_LAPTOP_BAUD` | `115200` *(follows `EX20_BAUD` if defined)* | USB Serial baud rate (`LAPTOP`) |
| `EX20_MAX_FRAME_LEN` | `512` | Maximum buffered frame bytes before drop |
| `EX20_RECV_TIMEOUT_MS` | `1000UL` | Frame read timeout in milliseconds |

---

## Examples

Included under [`examples/`](examples):
- [`basic_send_recv/basic_send_recv.ino`](examples/basic_send_recv/basic_send_recv.ino) — Type-tagged loopback & formatting showcase
- [`controller_to_controller/controller_to_controller.ino`](examples/controller_to_controller/controller_to_controller.ino) — Two-board UART bridge (`TX -> RX`, `RX <- TX`, shared `GND`)
- [`controller_to_laptop/controller_to_laptop.ino`](examples/controller_to_laptop/controller_to_laptop.ino) — USB Serial host bridge (set `EX20_DEBUG_MONITOR 1` to echo controller frames to Serial Monitor)

---

## License

Copyright (c) 2026 Vikalp Sharma. **All Rights Reserved.**  
Strict No-Copy Proprietary License — copying, redistribution, modification, or derivative use is strictly prohibited without prior written permission. See [`LICENSE`](LICENSE).
