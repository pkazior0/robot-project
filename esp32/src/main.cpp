#include <Arduino.h>

// Test bridge: PC (USB, Serial) <-> STM32 (Serial2: GPIO16 = RX, GPIO17 = TX)
// Everything typed in the monitor goes to the STM32, everything from the STM32 comes back.

void setup()
{
    Serial.begin(115200);
    Serial2.begin(115200, SERIAL_8N1, 16, 17);
    Serial.println("ESP32 bridge ready");
}

void loop()
{
    while (Serial.available() > 0) {
        Serial2.write(Serial.read());
    }
    while (Serial2.available() > 0) {
        Serial.write(Serial2.read());
    }
}