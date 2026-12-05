/**
 * controller_to_controller.ino
 * ───────────────────────────────────────────────────────────────────────────
 * EX20 v2.2.0 — Controller-to-Controller Communication
 *
 * Upload this sketch to TWO boards connected via RX/TX wires.
 * One board sends data, the other receives via recv(CONT).
 *
 * Wiring between two boards:
 *   Board A TX ──► Board B RX
 *   Board A RX ◄── Board B TX
 *   GND ─────────── GND (common ground!)
 *
 * Set IS_SENDER to true on one board and false on the other.
 * Open Serial Monitor at 115200 baud on both boards.
 * ───────────────────────────────────────────────────────────────────────────
 */

#include <EX20.h>

// ═══════════════════════════════════════════════════════════════════════════
// Set this to 'true' on the SENDER board, 'false' on the RECEIVER board.
#define IS_SENDER true
// ═══════════════════════════════════════════════════════════════════════════

void setup()
{
    Serial.begin(115200);
    while (!Serial) { delay(10); }
    delay(500);

    Serial.println(F("\n══════════════════════════════════════════"));
    Serial.println(F("  EX20 v2.2.0 — Controller ↔ Controller"));
    Serial.println(F("══════════════════════════════════════════"));

#if IS_SENDER
    Serial.println(F("  Role: SENDER\n"));
#else
    Serial.println(F("  Role: RECEIVER\n"));
#endif

    // Configure your board — uncomment the right one:
    // EX20.setController(EX20_XIAO, 7, 6);
    // EX20.setController(EX20_ESP32, 16, 17);
    // EX20.setController(EX20_ESP8266, 13, 12);
    // EX20.setController(EX20_ARDUINO, 2, 3);
}

void loop()
{
#if IS_SENDER
    // ── SENDER: transmit various types every 2 seconds ────────────────────
    Serial.println(F("Sending: Hello World"));
    EX20.send("Hello World");
    delay(500);

    Serial.println(F("Sending: 2026"));
    EX20.send(2026);
    delay(500);

    Serial.println(F("Sending: 98.6"));
    EX20.send(98.6);
    delay(500);

    Serial.println(F("Sending: true"));
    EX20.send(true);
    delay(2000);

    Serial.println(F("---"));

#else
    // ── RECEIVER: listen for incoming data ────────────────────────────────
    if (EX20.check(CONT) == 1) {
        String data = EX20.recv(CONT);
        int type = EX20.lastType();

        Serial.print(F("← Received: \""));
        Serial.print(data);
        Serial.print(F("\" ["));
        switch (type) {
            case EX20_STR:   Serial.print(F("STR"));   break;
            case EX20_INT:   Serial.print(F("INT"));   break;
            case EX20_FLOAT: Serial.print(F("FLOAT")); break;
            case EX20_BOOL:  Serial.print(F("BOOL"));  break;
        }
        Serial.println(F("]"));
    }

    delay(50);
#endif
}
