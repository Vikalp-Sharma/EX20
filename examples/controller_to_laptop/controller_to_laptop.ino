/**
 * controller_to_laptop.ino
 * ───────────────────────────────────────────────────────────────────────────
 * EX20 v2.2.0 — Controller <-> Laptop Communication
 *
 * The board sends sensor data to the laptop and receives commands.
 * On the laptop side, use the Python ex20 package at 115200 baud:
 *
 *   from ex20 import EX20
 *   comm = EX20("COM3")         # your serial port (default 115200 baud)
 *   data = comm.recv()          # receive from board
 *   comm.send("PING")           # send command to board
 *   comm.close()
 *
 * Set EX20_DEBUG_MONITOR to 1 ONLY when debugging manually in Serial Monitor
 * (keep 0 when talking to Python ex20 so debug lines don't mix with frames).
 * ───────────────────────────────────────────────────────────────────────────
 */

#include <EX20.h>

#define EX20_DEBUG_MONITOR 0

int sensorValue = 0;

void setup()
{
    Serial.begin(EX20_LAPTOP_BAUD);
    while (!Serial) { delay(10); }
    delay(500);

#if EX20_DEBUG_MONITOR
    Serial.println(F("\nEX20 v2.2.0 — Controller <-> Laptop ready."));
#endif
}

void loop()
{
    // ── Check for commands from laptop ────────────────────────────────────
    if (EX20.check(LAPTOP) == 1) {
        String cmd = EX20.recv(LAPTOP);

        if (cmd == "GET_SENSOR") {
            sensorValue = analogRead(A0);
            EX20.send(sensorValue, LAPTOP);
        } else if (cmd == "PING") {
            EX20.send("PONG", LAPTOP);
        } else if (cmd == "STATUS") {
            EX20.send(true, LAPTOP);
        }
#if EX20_DEBUG_MONITOR
        Serial.print(F("CMD="));
        Serial.println(cmd);
#endif
    }

    // ── Periodically send heartbeat ───────────────────────────────────────
    static unsigned long lastHeartbeat = 0;
    if (millis() - lastHeartbeat > 5000) {
        EX20.send("heartbeat", LAPTOP);
        lastHeartbeat = millis();
    }

    delay(50);
}
