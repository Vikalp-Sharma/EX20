/**
 * basic_send_recv.ino
 * ───────────────────────────────────────────────────────────────────────────
 * EX20 v2.2.0 — Basic Send & Receive Demo
 *
 * Demonstrates sending all data types (string, int, float, bool)
 * and receiving from the controller UART.
 *
 * Wiring (loopback test — connect TX to RX on same board):
 *   Xiao RP2040 : Pin 6 (TX) ──► Pin 7 (RX)
 *   ESP32       : Pin 17 (TX) ──► Pin 16 (RX)
 *   ESP8266     : GPIO12 (TX) ──► GPIO13 (RX)
 *   Arduino Uno : Pin 3 (TX) ──► Pin 2 (RX)
 *
 * Open Serial Monitor at 115200 baud.
 * ───────────────────────────────────────────────────────────────────────────
 */

#include <EX20.h>

void setup()
{
    Serial.begin(115200);
    while (!Serial) { delay(10); }
    delay(500);

    Serial.println(F("\n══════════════════════════════════"));
    Serial.println(F("  EX20 v2.2.0 — Basic Send/Recv"));
    Serial.println(F("══════════════════════════════════\n"));

    // ── Configure board and pins ──────────────────────────────────────────
    // EX20_AUTO auto-detects your board at compile time.
    // Change to EX20_XIAO, EX20_ESP32, EX20_ESP8266, or EX20_ARDUINO
    // if you want to be explicit.
    //
    // Pins: (RX, TX) — adjust for your board.
    // These defaults work for Xiao RP2040.
    // bool ok = EX20.setController(EX20_XIAO, 7, 6);
    // bool ok = EX20.setController(EX20_ESP32, 16, 17);
    // bool ok = EX20.setController(EX20_ESP8266, 13, 12);
    // bool ok = EX20.setController(EX20_ARDUINO, 2, 3);

    // Auto-detect with default pins:
    // (If you don't call setController, defaults are used automatically)

    // ── Send different data types ─────────────────────────────────────────
    Serial.println(F("Sending string: Hello"));
    EX20.send("Hello");
    delay(100);

    Serial.println(F("Sending int: 42"));
    EX20.send(42);
    delay(100);

    Serial.println(F("Sending float: 3.14"));
    EX20.send(3.14);
    delay(100);

    Serial.println(F("Sending bool: true"));
    EX20.send(true);
    delay(100);

    Serial.println(F("\nAll data sent! Waiting for loopback...\n"));
}

void loop()
{
    // ── Check for incoming data ───────────────────────────────────────────
    if (EX20.check(CONT) == 1) {
        String data = EX20.recv(CONT);
        int type = EX20.lastType();

        Serial.print(F("Received: "));
        Serial.print(data);
        Serial.print(F("  [type: "));

        switch (type) {
            case EX20_STR:   Serial.print(F("STRING")); break;
            case EX20_INT:   Serial.print(F("INT"));    break;
            case EX20_FLOAT: Serial.print(F("FLOAT"));  break;
            case EX20_BOOL:  Serial.print(F("BOOL"));   break;
        }
        Serial.println(F("]"));
    }

    delay(100);
}
