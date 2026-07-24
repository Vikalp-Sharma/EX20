/**
 * ╔═══════════════════════════════════════════════════════════════════════════╗
 * ║  EX20.cpp — Implementation                                              ║
 * ║  See EX20.h for full API documentation.                                 ║
 * ╚═══════════════════════════════════════════════════════════════════════════╝
 */

#include "EX20.h"

// ── Singleton ─────────────────────────────────────────────────────────────
EX20Class EX20;

// ── Constructor ───────────────────────────────────────────────────────────
EX20Class::EX20Class()
    : _board(EX20_AUTO),
      _rx(0),
      _tx(0),
      _configured(false),
      _started(false),
      _lastType(EX20_STR)
{
#if defined(ESP8266)
    _sw = nullptr;
#elif defined(__AVR__) && !defined(HAVE_HWSERIAL1)
    _sw = nullptr;
#endif
}

// ── Auto-detect board at compile time ─────────────────────────────────────
EX20Board EX20Class::_autoDetectBoard()
{
#if defined(ARDUINO_SEEED_XIAO_RP2040) || defined(ARDUINO_ARCH_RP2040)
    return EX20_XIAO;
#elif defined(ESP32)
    return EX20_ESP32;
#elif defined(ESP8266)
    return EX20_ESP8266;
#elif defined(__AVR__) || defined(ARDUINO_ARCH_AVR)
    return EX20_ARDUINO;
#else
    return EX20_ARDUINO;  // fallback
#endif
}

// ── Pin validation ────────────────────────────────────────────────────────
bool EX20Class::_validatePin(uint8_t pin)
{
    EX20Board board = _board;

    switch (board) {
        case EX20_XIAO:
            for (uint8_t i = 0; i < EX20_XIAO_PIN_COUNT; i++) {
                if (EX20_XIAO_PINS[i] == pin) return true;
            }
            return false;

        case EX20_ESP32:
            for (uint8_t i = 0; i < EX20_ESP32_PIN_COUNT; i++) {
                if (EX20_ESP32_PINS[i] == pin) return true;
            }
            return false;

        case EX20_ESP8266:
            for (uint8_t i = 0; i < EX20_ESP8266_PIN_COUNT; i++) {
                if (EX20_ESP8266_PINS[i] == pin) return true;
            }
            return false;

        case EX20_ARDUINO:
#if defined(ARDUINO_AVR_MEGA2560) || defined(ARDUINO_AVR_MEGA)
            return (pin <= EX20_MEGA_MAX_PIN);
#else
            for (uint8_t i = 0; i < EX20_UNO_PIN_COUNT; i++) {
                if (EX20_UNO_PINS[i] == pin) return true;
            }
            return false;
#endif

        default:
            return true;  // EX20_AUTO already resolved
    }
}

// ── Board name for error messages ─────────────────────────────────────────
static const char* _boardName(EX20Board b)
{
    switch (b) {
        case EX20_XIAO:    return "XIAO RP2040";
        case EX20_ESP32:   return "ESP32";
        case EX20_ESP8266: return "ESP8266";
        case EX20_ARDUINO: return "ARDUINO";
        default:           return "UNKNOWN";
    }
}

// ── setController() ───────────────────────────────────────────────────────
bool EX20Class::setController(EX20Board board, uint8_t rx, uint8_t tx)
{
    // Resolve auto-detect
    if (board == EX20_AUTO) {
        _board = _autoDetectBoard();
    } else {
        _board = board;
    }

    // Fix for Xiao RP2040 where D7 is GPIO1 and D6 is GPIO0
    // If the user passes 7 and 6 (as per README), map to valid UART GPIOs
    if (_board == EX20_XIAO) {
        if (rx == 7) rx = 1;
        if (tx == 6) tx = 0;
    }

    // Validate RX pin
    if (!_validatePin(rx)) {
        Serial.begin(115200);
        Serial.print(F("EX20 ERROR: Pin "));
        Serial.print(rx);
        Serial.print(F(" is not a valid RX pin for "));
        Serial.println(_boardName(_board));
        return false;
    }

    // Validate TX pin
    if (!_validatePin(tx)) {
        Serial.begin(115200);
        Serial.print(F("EX20 ERROR: Pin "));
        Serial.print(tx);
        Serial.print(F(" is not a valid TX pin for "));
        Serial.println(_boardName(_board));
        return false;
    }

    // If already running, tear down old serial
    if (_started) {
#if defined(ESP8266)
        if (_sw) { _sw->end(); delete _sw; _sw = nullptr; }
#elif defined(__AVR__) && !defined(HAVE_HWSERIAL1)
        if (_sw) { _sw->end(); delete _sw; _sw = nullptr; }
#elif defined(ESP32)
        Serial1.end();
#else
        Serial1.end();
#endif
        _started = false;
    }

    _rx = rx;
    _tx = tx;
    _configured = true;

    return true;
}

// ── _begin() — lazy init ─────────────────────────────────────────────────
void EX20Class::_begin()
{
    if (_started) return;

    // Always init USB Serial for LAPTOP communication
    if (!Serial) {
        Serial.begin(115200);
    }

    // If not configured, auto-detect board with default pins
    if (!_configured) {
        _board = _autoDetectBoard();
        switch (_board) {
            case EX20_XIAO:
                _rx = 1;  _tx = 0;   // Xiao RP2040 D7/D6 (GPIO 1 and 0)
                break;
            case EX20_ESP32:
                _rx = 16; _tx = 17;  // ESP32 default UART2
                break;
            case EX20_ESP8266:
                _rx = 13; _tx = 12;  // GPIO13/GPIO12
                break;
            case EX20_ARDUINO:
            default:
                _rx = 2;  _tx = 3;   // SoftwareSerial defaults
                break;
        }
        _configured = true;
    }

    // Init controller UART
#if defined(ESP8266)
    if (!_sw) {
        _sw = new SoftwareSerial(_rx, _tx);
    }
    _sw->begin(EX20_BAUD);

#elif defined(ESP32)
    Serial1.begin(EX20_BAUD, SERIAL_8N1, _rx, _tx);

#elif defined(ARDUINO_ARCH_RP2040)
    Serial1.setRX(_rx);
    Serial1.setTX(_tx);
    Serial1.begin(EX20_BAUD);

#elif defined(__AVR__)
    #if defined(HAVE_HWSERIAL1)
        // Mega / Leonardo — use hardware Serial1
        Serial1.begin(EX20_BAUD);
    #else
        // Uno / Nano — use SoftwareSerial
        if (!_sw) {
            _sw = new SoftwareSerial(_rx, _tx);
        }
        _sw->begin(EX20_BAUD);
    #endif

#else
    // Generic fallback
    Serial1.begin(EX20_BAUD);
#endif

    _started = true;
}

// ── _getStream() — return the right serial port ──────────────────────────
Stream* EX20Class::_getStream(EX20Source source)
{
    if (source == LAPTOP) {
        return &Serial;
    }

    // CONT — controller UART
#if defined(ESP8266)
    return _sw;
#elif defined(__AVR__) && !defined(HAVE_HWSERIAL1)
    return _sw;
#else
    return &Serial1;
#endif
}

// ── Hex encoding ─────────────────────────────────────────────────────────
String EX20Class::_toHex(const String& s)
{
    String hex;
    hex.reserve(s.length() * 2);

    for (size_t i = 0; i < s.length(); i++) {
        uint8_t b = (uint8_t)s[i];

        uint8_t hi = b >> 4;
        hex += (char)(hi < 10 ? '0' + hi : 'A' + hi - 10);

        uint8_t lo = b & 0x0F;
        hex += (char)(lo < 10 ? '0' + lo : 'A' + lo - 10);
    }

    return hex;
}

// ── Hex decoding ─────────────────────────────────────────────────────────
String EX20Class::_fromHex(const String& hex)
{
    String result;
    result.reserve(hex.length() / 2);

    for (size_t i = 0; i + 1 < hex.length(); i += 2) {
        char hi_c = hex[i];
        char lo_c = hex[i + 1];

        auto isHex = [](char c) -> bool {
            return (c >= '0' && c <= '9') ||
                   (c >= 'A' && c <= 'F') ||
                   (c >= 'a' && c <= 'f');
        };

        if (!isHex(hi_c) || !isHex(lo_c)) continue;

        auto nibble = [](char c) -> uint8_t {
            if (c >= '0' && c <= '9') return (uint8_t)(c - '0');
            if (c >= 'A' && c <= 'F') return (uint8_t)(c - 'A' + 10);
            return (uint8_t)(c - 'a' + 10);
        };

        uint8_t val = (nibble(hi_c) << 4) | nibble(lo_c);
        result += (char)val;
    }

    return result;
}

// ── _sendTagged() — internal tagged send ─────────────────────────────────
void EX20Class::_sendTagged(char tag, const String& payload, EX20Source dest)
{
    _begin();

    String hex = _toHex(payload);
    String msg = String(tag) + ":" + hex + "\n";

    if (dest == BOTH || dest == CONT) {
        Stream* stream = _getStream(CONT);
        if (stream) {
            stream->print(msg);
        }
    }

    if (dest == BOTH || dest == LAPTOP) {
        Stream* stream = _getStream(LAPTOP);
        if (stream) {
            stream->print(msg);
        }
    }
}

// ── send() overloads ─────────────────────────────────────────────────────

void EX20Class::send(const String& data, EX20Source dest)
{
    _sendTagged('S', data, dest);
}

void EX20Class::send(const char* data, EX20Source dest)
{
    _sendTagged('S', String(data), dest);
}

void EX20Class::send(int data, EX20Source dest)
{
    _sendTagged('I', String(data), dest);
}

void EX20Class::send(long data, EX20Source dest)
{
    _sendTagged('I', String(data), dest);
}

void EX20Class::send(float data, EX20Source dest)
{
    _sendTagged('F', String(data, 6), dest);
}

void EX20Class::send(double data, EX20Source dest)
{
    _sendTagged('F', String(data, 6), dest);
}

void EX20Class::send(bool data, EX20Source dest)
{
    _sendTagged('B', data ? "true" : "false", dest);
}

// ── recv() ───────────────────────────────────────────────────────────────
String EX20Class::recv(EX20Source source)
{
    _begin();

    Stream* stream = _getStream(source);
    if (!stream) return String();

    // Read until newline delimiter
    stream->setTimeout(1000);
    String raw = stream->readStringUntil('\n');

    if (raw.length() < 3) return String();  // minimum: "X:YY"

    // Parse type tag
    char tag = raw[0];
    // raw[1] should be ':'
    if (raw[1] != ':') return String();

    String hexPayload = raw.substring(2);
    hexPayload.trim();  // remove any \r or whitespace

    String decoded = _fromHex(hexPayload);

    // Set last type
    switch (tag) {
        case 'S': _lastType = EX20_STR;   break;
        case 'I': _lastType = EX20_INT;   break;
        case 'F': _lastType = EX20_FLOAT; break;
        case 'B': _lastType = EX20_BOOL;  break;
        default:  _lastType = EX20_STR;   break;
    }

    return decoded;
}

// ── check() ──────────────────────────────────────────────────────────────
int EX20Class::check(EX20Source source)
{
    _begin();

    Stream* stream = _getStream(source);
    if (!stream) return 2;

    return (stream->available() > 0) ? 1 : 2;
}

// ── lastType() ───────────────────────────────────────────────────────────
int EX20Class::lastType()
{
    return _lastType;
}
