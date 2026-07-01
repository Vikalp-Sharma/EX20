/**
 * controller_to_laptop.ino
 * ───────────────────────────────────────────────────────────────────────────
 * EX20 v2.0 — Controller ↔ Laptop Communication
 *
 * The board sends sensor data to the laptop and receives commands.
 * On the laptop side, use the Python pip package:
 *
 *   pip install ex20
 *
 *   from ex20 import EX20
 *   comm = EX20("COM3")        # your port
 *   data = comm.recv()          # receive from board
 *   comm.send("LED_ON")         # send command to board
 *   comm.close()
 *
 * Open Serial Monitor at 115200 baud to see debug output.
 * NOTE: Close Serial Monitor before running the Python script,
 *       since only one program can use the port at a time.
 * ───────────────────────────────────────────────────────────────────────────
 */

#include <EX20.h>

// Simulated sensor value
int sensorValue = 0;

void setup()
{
    Serial.begin(115200);
    while (!Serial) { delay(10); }
    delay(500);

    Serial.println(F("\n══════════════════════════════════════════"));
    Serial.println(F("  EX20 v2.0 — Controller ↔ Laptop"));
    Serial.println(F("══════════════════════════════════════════\n"));

    // No setController needed for laptop communication!
    // EX20 uses Serial (USB) for LAPTOP source automatically.
    // If you also want controller-to-controller, configure pins:
    // EX20.setController(EX20_ESP32, 16, 17);

    Serial.println(F("Ready. Waiting for laptop commands..."));
    Serial.println(F("(Use the Python ex20 package on your PC)\n"));
}

void loop()
{
    // ── Check for commands from laptop ────────────────────────────────────
    if (EX20.check(LAPTOP) == 1) {
        String cmd = EX20.recv(LAPTOP);
        int type = EX20.lastType();

        Serial.print(F("Laptop says: \""));
        Serial.print(cmd);
        Serial.println(F("\""));

        // Respond to commands
        if (cmd == "GET_SENSOR") {
            // Send back a sensor reading
            sensorValue = analogRead(A0);
            EX20.send(sensorValue);
            Serial.print(F("  → Sent sensor value: "));
            Serial.println(sensorValue);
        }
        else if (cmd == "PING") {
            EX20.send("PONG");
            Serial.println(F("  → Sent PONG"));
        }
        else if (cmd == "STATUS") {
            EX20.send(true);
            Serial.println(F("  → Sent status: true"));
        }
        else {
            Serial.println(F("  → Unknown command"));
        }
    }

    // ── Periodically send heartbeat ───────────────────────────────────────
    static unsigned long lastHeartbeat = 0;
    if (millis() - lastHeartbeat > 5000) {
        EX20.send("heartbeat");
        Serial.println(F("♥ Sent heartbeat to laptop"));
        lastHeartbeat = millis();
    }

    delay(50);
}
