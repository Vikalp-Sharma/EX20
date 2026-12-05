/**
 * ╔═══════════════════════════════════════════════════════════════════════════╗
 * ║  EX20.cpp — Implementation                                              ║
 * ║  See EX20.h for full API documentation.                                 ║
 * ╚═══════════════════════════════════════════════════════════════════════════╝
 */

#include "EX20.h"

// ── Singleton ─────────────────────────────────────────────────────────────
EX20Class EX20;

// ── Constructor / Destructor ──────────────────────────────────────────────
EX20Class::EX20Class()
    : _board(EX20_AUTO),
      _rx(0),
      _tx(0),
      _configured(false),
      _started(false),
      _serialBegun(false),
      _lastType(EX20_STR)
{
#if defined(ESP8266)
    _sw = nullptr;
#elif defined(__AVR__) && !defined(HAVE_HWSERIAL1)
    _sw = nullptr;
#endif
}

EX20Class::~EX20Class()
{
#if defined(ESP8266) || (defined(__AVR__) && !defined(HAVE_HWSERIAL1))
    if (_sw) {
        _sw->end();
        delete _sw;
        _sw = nullptr;
    }
#endif
}

void EX20Class::_ensureLaptopSerial()
{
    if (!_serialBegun) {
        Serial.begin(EX20_LAPTOP_BAUD);
        _serialBegun = true;
    }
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
    return EX20_ARDUINO;
#endif
}

// ── Pin validation ────────────────────────────────────────────────────────
bool EX20Class::_validatePin(uint8_t pin, bool isRx)
{
    switch (_board) {
        case EX20_XIAO:
            if (isRx) return (pin == 1 || pin == 29);
            return (pin == 0 || pin == 28);

        case EX20_ESP32:
            for (uint8_t i = 0; i < EX20_ESP32_PIN_COUNT; i++) {
                if (EX20_ESP32_PINS[i] == pin) return true;
            }
            if (isRx) {
                for (uint8_t i = 0; i < EX20_ESP32_RX_ONLY_CNT; i++) {
                    if (EX20_ESP32_RX_ONLY[i] == pin) return true;
                }
            }
            return false;

        case EX20_ESP8266:
            for (uint8_t i = 0; i < EX20_ESP8266_PIN_COUNT; i++) {
                if (EX20_ESP8266_PINS[i] == pin) return true;
            }
            return false;

        case EX20_ARDUINO:
#if defined(ARDUINO_AVR_MEGA2560) || defined(ARDUINO_AVR_MEGA)
            return (pin >= 2 && pin <= EX20_MEGA_MAX_PIN);
#else
            for (uint8_t i = 0; i < EX20_UNO_PIN_COUNT; i++) {
                if (EX20_UNO_PINS[i] == pin) return true;
            }
            return false;
#endif

        default:
            return true;
    }
}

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
    if (board == EX20_AUTO) {
        _board = _autoDetectBoard();
    } else {
        _board = board;
    }

    // Convenience remap for Xiao RP2040 silkscreen numbers (D7/D6 == 7/6 -> GPIO 1/0)
    if (_board == EX20_XIAO && rx == 7 && tx == 6) {
        rx = 1;
        tx = 0;
    }

    if (rx == tx) {
        _ensureLaptopSerial();
        Serial.println(F("EX20 ERROR: RX and TX pins must be distinct."));
        return false;
    }

    if (!_validatePin(rx, true)) {
        _ensureLaptopSerial();
        Serial.print(F("EX20 ERROR: Pin "));
        Serial.print(rx);
        Serial.print(F(" is not a valid RX pin for "));
        Serial.println(_boardName(_board));
        return false;
    }

    if (!_validatePin(tx, false)) {
        _ensureLaptopSerial();
        Serial.print(F("EX20 ERROR: Pin "));
        Serial.print(tx);
        Serial.print(F(" is not a valid TX pin for "));
        Serial.println(_boardName(_board));
        return false;
    }

    // Tear down any active controller serial before reconfiguring
    if (_started) {
#if defined(ESP8266) || (defined(__AVR__) && !defined(HAVE_HWSERIAL1))
        if (_sw) {
            _sw->end();
            delete _sw;
            _sw = nullptr;
        }
#else
        Serial1.end();
#endif
        _started = false;
    }

    _rx = rx;
    _tx = tx;
    _configured = true;

    // Eagerly start RX UART so incoming frames before first check/recv aren't dropped
    _begin();
    return true;
}

// ── _begin() ──────────────────────────────────────────────────────────────
void EX20Class::_begin()
{
    if (_started) return;

    _ensureLaptopSerial();

    if (!_configured) {
        _board = _autoDetectBoard();
        switch (_board) {
            case EX20_XIAO:
                _rx = 1;  _tx = 0;
                break;
            case EX20_ESP32:
                _rx = 16; _tx = 17;
                break;
            case EX20_ESP8266:
                _rx = 13; _tx = 12;
                break;
            case EX20_ARDUINO:
            default:
                _rx = 2;  _tx = 3;
                break;
        }
        _configured = true;
    }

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
        Serial1.begin(EX20_BAUD);
    #else
        if (!_sw) {
            _sw = new SoftwareSerial(_rx, _tx);
        }
        _sw->begin(EX20_BAUD);
    #endif

#else
    Serial1.begin(EX20_BAUD);
#endif

    _started = true;
}

// ── _getStream() ──────────────────────────────────────────────────────────
Stream* EX20Class::_getStream(EX20Source source)
{
    if (source == LAPTOP) {
        return &Serial;
    }

#if defined(ESP8266) || (defined(__AVR__) && !defined(HAVE_HWSERIAL1))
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
        uint8_t lo = b & 0x0F;
        hex += (char)(hi < 10 ? '0' + hi : 'A' + hi - 10);
        hex += (char)(lo < 10 ? '0' + lo : 'A' + lo - 10);
    }

    return hex;
}

// ── Hex decoding (strict even-length & valid hex validation) ─────────────
bool EX20Class::_fromHex(const String& hex, String& out)
{
    out = String();
    if ((hex.length() & 1U) != 0U) {
        return false;
    }

    out.reserve(hex.length() / 2);

    auto hexNibble = [](char c, uint8_t& nib) -> bool {
        if (c >= '0' && c <= '9') { nib = (uint8_t)(c - '0'); return true; }
        if (c >= 'A' && c <= 'F') { nib = (uint8_t)(c - 'A' + 10); return true; }
        if (c >= 'a' && c <= 'f') { nib = (uint8_t)(c - 'a' + 10); return true; }
        return false;
    };

    for (size_t i = 0; i < hex.length(); i += 2) {
        uint8_t hi = 0, lo = 0;
        if (!hexNibble(hex[i], hi) || !hexNibble(hex[i + 1], lo)) {
            out = String();
            return false;
        }
        uint8_t val = (uint8_t)((hi << 4) | lo);
        out += (char)val;
    }

    return true;
}

// ── _sendTagged() ─────────────────────────────────────────────────────────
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
void EX20Class::send(const String& data, EX20Source dest)        { _sendTagged('S', data, dest); }
void EX20Class::send(const char* data, EX20Source dest)          { _sendTagged('S', data ? String(data) : String(), dest); }
void EX20Class::send(int data, EX20Source dest)                  { _sendTagged('I', String(data), dest); }
void EX20Class::send(unsigned int data, EX20Source dest)         { _sendTagged('I', String(data), dest); }
void EX20Class::send(long data, EX20Source dest)                 { _sendTagged('I', String(data), dest); }
void EX20Class::send(unsigned long data, EX20Source dest)        { _sendTagged('I', String(data), dest); }
void EX20Class::send(float data, EX20Source dest)                { _sendTagged('F', String(data, 6), dest); }
void EX20Class::send(double data, EX20Source dest)               { _sendTagged('F', String(data, 6), dest); }
void EX20Class::send(bool data, EX20Source dest)                 { _sendTagged('B', data ? "true" : "false", dest); }

// ── recv() (bounded & timeout-safe) ──────────────────────────────────────
String EX20Class::recv(EX20Source source)
{
    _begin();

    Stream* stream = _getStream(source);
    if (!stream) return String();

    String raw;
    raw.reserve(64);
    unsigned long startMs = millis();
    bool gotNewline = false;

    while ((millis() - startMs) < EX20_RECV_TIMEOUT_MS) {
        while (stream->available() > 0) {
            int ch = stream->read();
            if (ch < 0) break;
            if (ch == '\n') {
                gotNewline = true;
                break;
            }
            if (ch == '\r') continue;
            if (raw.length() < EX20_MAX_FRAME_LEN) {
                raw += (char)ch;
            } else {
                // Overlong noisy line: flush until newline and reject frame
                return String();
            }
        }
        if (gotNewline) break;
        delay(1);
    }

    if (raw.length() < 2 || raw[1] != ':') {
        return String();
    }

    char tag = raw[0];
    int parsedType;
    switch (tag) {
        case 'S': parsedType = EX20_STR;   break;
        case 'I': parsedType = EX20_INT;   break;
        case 'F': parsedType = EX20_FLOAT; break;
        case 'B': parsedType = EX20_BOOL;  break;
        default:  return String();
    }

    String hexPayload = raw.substring(2);
    hexPayload.trim();

    String decoded;
    if (!_fromHex(hexPayload, decoded)) {
        return String();
    }

    _lastType = parsedType;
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
