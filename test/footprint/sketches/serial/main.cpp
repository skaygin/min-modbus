// SPDX-License-Identifier: MIT
// Copyright (c) 2016-2026 Serkan KAYGIN
//
// Serial echo, no Modbus: the comparison point. What a map sketch has more than this is
// the cost of the library and of the device's own data.
#include <Arduino.h>
void setup() { Serial.begin(9600, SERIAL_7E1); }
void loop()
{
    if (Serial.available())
        Serial.write(Serial.read());
}
