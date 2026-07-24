/**
 * ╔═══════════════════════════════════════════════════════════════════════════╗
 * ║  EX20 v2.0 — Universal Multi-Board Communication Library                ║
 * ║  Platforms : Xiao RP2040 · ESP32 · ESP8266 · Arduino (Uno/Mega/Nano)    ║
 * ║  Protocol  : Type-tagged hex-encoded serial                             ║
 * ║  Author    : Vikalp-Sharma (ˢᵉᶻᵒ)                                      ║
 * ╚═══════════════════════════════════════════════════════════════════════════╝
 *
 * API:
 *   EX20.setController(board, rx, tx);   // configure board & pins
 *   EX20.send("Hello");                  // send string
 *   EX20.send(123);                      // send int
 *   EX20.send(3.14);                     // send float
 *   EX20.send(true);                     // send bool
 *   String s = EX20.recv(LAPTOP);        // receive from USB serial
 *   String s = EX20.recv(CONT);          // receive from controller UART
 *   int st   = EX20.check(CONT);         // 1 = data waiting, 2 = nothing
 *   int t    = EX20.lastType();          // EX20_STR / EX20_INT / etc.
 */

#pragma once
#ifndef EX20_H
#define EX20_H

#include <Arduino.h>

// ── Platform serial includes ──────────────────────────────────────────────
#if defined(ESP8266)
    #include <SoftwareSerial.h>
#elif defined(ESP32)
    // ESP32 has HardwareSerial built in
#elif defined(ARDUINO_ARCH_RP2040)
    // RP2040 has Serial1 built in
#elif defined(__AVR__)
    // AVR boards — check if hardware Serial1 exists
    #if !defined(HAVE_HWSERIAL1)
        #include <SoftwareSerial.h>
    #endif
#endif

// ── Default baud rate ─────────────────────────────────────────────────────
#ifndef EX20_BAUD
    #define EX20_BAUD 9600
#endif

// ── Board identifiers ────────────────────────────────────────────────────
enum EX20Board {
    EX20_AUTO = 0,     // auto-detect at compile time
    EX20_XIAO,         // Seeed Xiao RP2040
    EX20_ESP32,        // ESP32 / ESP32-S2 / ESP32-S3
    EX20_ESP8266,      // ESP8266 / NodeMCU / ESP-01S
    EX20_ARDUINO       // Arduino Uno / Mega / Nano / Leonardo
};

// ── Data source (where to receive from) ──────────────────────────────────
enum EX20Source {
    LAPTOP = 0,        // USB Serial (Serial)
    CONT   = 1,        // Controller UART (Serial1/Serial2/SoftwareSerial)
    BOTH   = 2         // Broadcast to both LAPTOP and CONT
};

// ── Data type tags ───────────────────────────────────────────────────────
#define EX20_STR    0
#define EX20_INT    1
#define EX20_FLOAT  2
#define EX20_BOOL   3

// ── Valid pin maps per board ─────────────────────────────────────────────
// Xiao RP2040 exposed GPIO pins
static const uint8_t EX20_XIAO_PINS[]    = {0, 1, 2, 3, 4, 6, 7, 26, 27, 28, 29};
static const uint8_t EX20_XIAO_PIN_COUNT = 11;

// ESP32 UART-capable GPIO pins
static const uint8_t EX20_ESP32_PINS[]    = {1, 2, 3, 4, 5, 12, 13, 14, 15, 16, 17,
                                              18, 19, 21, 22, 23, 25, 26, 27, 32, 33};
static const uint8_t EX20_ESP32_PIN_COUNT = 21;

// ESP8266 usable digital pins for SoftwareSerial
static const uint8_t EX20_ESP8266_PINS[]    = {0, 1, 2, 3, 4, 5, 12, 13, 14, 15};
static const uint8_t EX20_ESP8266_PIN_COUNT = 10;

// Arduino Uno / Nano digital pins
static const uint8_t EX20_UNO_PINS[]    = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13};
static const uint8_t EX20_UNO_PIN_COUNT = 14;

// Arduino Mega has pins 0-53 — validated by range, not array
static const uint8_t EX20_MEGA_MAX_PIN = 53;

// ─────────────────────────────────────────────────────────────────────────
class EX20Class {
public:
    EX20Class();

    /**
     * Configure the board type and RX/TX pins.
     * Call BEFORE any send/recv/check.
     * Returns false and prints error if the pins are invalid.
     *
     * @param board  EX20_XIAO, EX20_ESP32, EX20_ESP8266, EX20_ARDUINO, or EX20_AUTO
     * @param rx     RX pin number
     * @param tx     TX pin number
     */
    bool setController(EX20Board board, uint8_t rx, uint8_t tx);

    // ── Send data (auto type detection) ──────────────────────────────────
    void send(const String& data, EX20Source dest = BOTH); // → tagged as string
    void send(const char* data, EX20Source dest = BOTH);   // → tagged as string
    void send(int data, EX20Source dest = BOTH);           // → tagged as int
    void send(long data, EX20Source dest = BOTH);          // → tagged as int
    void send(float data, EX20Source dest = BOTH);         // → tagged as float
    void send(double data, EX20Source dest = BOTH);        // → tagged as float
    void send(bool data, EX20Source dest = BOTH);          // → tagged as bool

    /**
     * Receive data from the specified source.
     * LAPTOP = USB Serial, CONT = Controller UART.
     * Returns the decoded string payload.
     * Use lastType() to get the type tag of the received data.
     */
    String recv(EX20Source source = CONT);

    /**
     * Non-blocking check if data is available.
     * Returns 1 if data is waiting, 2 if nothing.
     */
    int check(EX20Source source = CONT);

    /**
     * Get the type of the last received message.
     * Returns EX20_STR, EX20_INT, EX20_FLOAT, or EX20_BOOL.
     */
    int lastType();

private:
    void    _begin();
    void    _sendTagged(char tag, const String& payload, EX20Source dest);
    String  _toHex(const String& s);
    String  _fromHex(const String& hex);
    bool    _validatePin(uint8_t pin);
    Stream* _getStream(EX20Source source);
    EX20Board _autoDetectBoard();

    EX20Board _board;
    uint8_t   _rx;
    uint8_t   _tx;
    bool      _configured;
    bool      _started;
    int       _lastType;

#if defined(ESP8266)
    SoftwareSerial* _sw;
#elif defined(__AVR__) && !defined(HAVE_HWSERIAL1)
    SoftwareSerial* _sw;
#endif
};

// ── Singleton ─────────────────────────────────────────────────────────────
extern EX20Class EX20;

#endif // EX20_H
