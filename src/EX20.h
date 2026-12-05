/**
 * ╔═══════════════════════════════════════════════════════════════════════════╗
 * ║  EX20 v2.2.0 — Universal Multi-Board Communication Library              ║
 * ║  Platforms : Xiao RP2040 · ESP32 · ESP8266 · Arduino (Uno/Mega/Nano)    ║
 * ║  Protocol  : Type-tagged hex-encoded serial                             ║
 * ║  Author    : Vikalp-Sharma                                              ║
 * ╚═══════════════════════════════════════════════════════════════════════════╝
 *
 * API:
 *   EX20.setController(board, rx, tx);   // configure board & pins
 *   EX20.send("Hello");                  // send string
 *   EX20.send(123);                      // send int
 *   EX20.send(millis());                 // send unsigned long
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

// ── Default baud rates ────────────────────────────────────────────────────
#ifdef EX20_BAUD
    #define _EX20_CUSTOM_BAUD 1
#else
    #define EX20_BAUD 9600
#endif

#ifndef EX20_LAPTOP_BAUD
    #ifdef _EX20_CUSTOM_BAUD
        #define EX20_LAPTOP_BAUD EX20_BAUD
    #else
        #define EX20_LAPTOP_BAUD 115200
    #endif
#endif

#ifndef EX20_MAX_FRAME_LEN
    #define EX20_MAX_FRAME_LEN 512
#endif

#ifndef EX20_RECV_TIMEOUT_MS
    #define EX20_RECV_TIMEOUT_MS 1000UL
#endif

// ── Board identifiers ────────────────────────────────────────────────────
enum EX20Board {
    EX20_AUTO = 0,     // auto-detect at compile time
    EX20_XIAO,         // Seeed Xiao RP2040 / RP2040 UART0
    EX20_ESP32,        // ESP32 / ESP32-S2 / ESP32-S3
    EX20_ESP8266,      // ESP8266 / NodeMCU / Wemos D1
    EX20_ARDUINO       // Arduino Uno / Mega / Nano / Leonardo
};

// ── Data source (where to receive from) ──────────────────────────────────
enum EX20Source {
    LAPTOP = 0,        // USB Serial (Serial)
    CONT   = 1,        // Controller UART (Serial1/SoftwareSerial)
    BOTH   = 2         // Broadcast to both LAPTOP and CONT
};

// ── Data type tags ───────────────────────────────────────────────────────
#define EX20_STR    0
#define EX20_INT    1
#define EX20_FLOAT  2
#define EX20_BOOL   3

// ── Valid pin maps per board (excluding UART0 USB & boot-strapping pins) ──
// RP2040 UART0-capable exposed GPIOs on Xiao (TX: 0, 28; RX: 1, 29)
static const uint8_t EX20_XIAO_PINS[]    = {0, 1, 28, 29};
static const uint8_t EX20_XIAO_PIN_COUNT = 4;

// ESP32 safe UART TX/RX GPIOs (excludes UART0 1/3 and strapping pin 12)
static const uint8_t EX20_ESP32_PINS[]       = {2, 4, 5, 13, 14, 15, 16, 17, 18,
                                                19, 21, 22, 23, 25, 26, 27, 32, 33};
static const uint8_t EX20_ESP32_PIN_COUNT    = 18;
// ESP32 input-only GPIOs valid for RX
static const uint8_t EX20_ESP32_RX_ONLY[]    = {34, 35, 36, 39};
static const uint8_t EX20_ESP32_RX_ONLY_CNT  = 4;

// ESP8266 safe GPIO pins for SoftwareSerial (excludes 0/1/2/3/15 boot/UART0)
static const uint8_t EX20_ESP8266_PINS[]     = {4, 5, 12, 13, 14};
static const uint8_t EX20_ESP8266_PIN_COUNT  = 5;

// Arduino Uno / Nano safe digital pins (excludes hardware UART0 pins 0 & 1)
static const uint8_t EX20_UNO_PINS[]         = {2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13};
static const uint8_t EX20_UNO_PIN_COUNT      = 12;

// Arduino Mega digital pins (excludes UART0 pins 0 & 1)
static const uint8_t EX20_MEGA_MAX_PIN       = 53;

// ─────────────────────────────────────────────────────────────────────────
class EX20Class {
public:
    EX20Class();
    ~EX20Class();

    EX20Class(const EX20Class&) = delete;
    EX20Class& operator=(const EX20Class&) = delete;

    /**
     * Configure the board type and RX/TX pins, then start controller UART.
     * Returns false and prints error if the pins are invalid.
     */
    bool setController(EX20Board board, uint8_t rx, uint8_t tx);

    // ── Send data (auto type detection) ──────────────────────────────────
    void send(const String& data, EX20Source dest = BOTH);  // -> tagged as string
    void send(const char* data, EX20Source dest = BOTH);    // -> tagged as string
    void send(int data, EX20Source dest = BOTH);            // -> tagged as int
    void send(unsigned int data, EX20Source dest = BOTH);   // -> tagged as int
    void send(long data, EX20Source dest = BOTH);           // -> tagged as int
    void send(unsigned long data, EX20Source dest = BOTH);  // -> tagged as int
    void send(float data, EX20Source dest = BOTH);          // -> tagged as float
    void send(double data, EX20Source dest = BOTH);         // -> tagged as float
    void send(bool data, EX20Source dest = BOTH);           // -> tagged as bool

    /**
     * Receive a bounded, validated frame from the specified source.
     * LAPTOP = USB Serial, CONT = Controller UART.
     * Returns decoded payload (or empty String on timeout / invalid frame).
     */
    String recv(EX20Source source = CONT);

    /**
     * Non-blocking check if data is waiting in the RX buffer.
     * Returns 1 if data is waiting, 2 if nothing.
     */
    int check(EX20Source source = CONT);

    /**
     * Get the type of the last successfully received message.
     * Returns EX20_STR, EX20_INT, EX20_FLOAT, or EX20_BOOL.
     */
    int lastType();

private:
    void    _begin();
    void    _ensureLaptopSerial();
    void    _sendTagged(char tag, const String& payload, EX20Source dest);
    String  _toHex(const String& s);
    bool    _fromHex(const String& hex, String& out);
    bool    _validatePin(uint8_t pin, bool isRx);
    Stream* _getStream(EX20Source source);
    EX20Board _autoDetectBoard();

    EX20Board _board;
    uint8_t   _rx;
    uint8_t   _tx;
    bool      _configured;
    bool      _started;
    bool      _serialBegun;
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
