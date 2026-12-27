# MinModbus

A Modbus server library for Arduino boards that is meant to stay small. On a serial line, a
server is the device that the serial specification calls a slave.

**Status: work in progress.** Nothing is released, there are no examples yet, and the
interface may still change. What is written works: the Modbus ASCII and RTU servers have run on
an Arduino Mega and on an ESP32, driven by an independent client (pymodbus). The TCP server is
not written yet. The order of work is in [docs/PLAN.md](docs/PLAN.md).

The library is a rewrite of code from 2016. The first four commits of this repository hold that
old code as it was, and `legacy/` keeps it in the tree until the new code has replaced it.

## The idea

The firmware describes its registers once, as tables in flash, one for each Modbus table it has
(coils, discrete inputs, input registers, holding registers). In a table, an address range is
backed by constants in flash, variables in RAM, bytes in EEPROM or a function of the sketch.
The library walks the tables to answer requests, instead of the sketch writing its own address
`switch`.

```cpp
#include <MinModbus.h>

const uint16_t identity[2] PROGMEM = {0x1234, 0x0100};
uint16_t settings[8];

const ModbusEntry inputRegisters[] PROGMEM = {
    MODBUS_ROM_WORDS(0x0000, identity, 2),
};
const ModbusEntry holdingRegisters[] PROGMEM = {
    MODBUS_RAM_WORDS(0x0200, settings, 8),
};

// coils, discrete inputs, input registers, holding registers
const ModbusMap deviceMap PROGMEM = {
    MODBUS_NO_TABLE,
    MODBUS_NO_TABLE,
    MODBUS_INPUT_REGISTERS(inputRegisters),
    MODBUS_HOLDING_REGISTERS(holdingRegisters),
};

uint8_t frame[MODBUS_FRAME_SIZE];
ModbusRtu modbus(Serial, deviceMap, 1, frame, MODBUS_RTU_SILENCE(9600));

void setup() { Serial.begin(9600, SERIAL_8E1); }
void loop() { modbus.poll(); }
```

- Modbus RTU and ASCII servers over any `Stream`; function codes 01 to 06, 15 and 16, with
  broadcast. A TCP server over any `Client` is planned.
- No heap; the map takes no RAM; a table or a kind of entry that a sketch does not use is not
  linked.
- RS-485: the sketch gives `poll()` a function that switches the transceiver; the library
  touches no pin.
- AVR (Uno, Mega) and ESP32.

## Size

Measured, not estimated: the sketches in [test/footprint/](test/footprint/) are built in CI and
their sizes compared with a baseline. On an Uno, over a sketch that only echoes its serial port:

| Device | Flash, bytes |
|---|---|
| RTU server, one entry of holding registers | 1444 |
| RTU server, all four tables and every kind of entry | 3076 |
| RTU server for a device that is only read | 1180 |

An ASCII server is 16 bytes less. In RAM an RTU endpoint takes 17 bytes and its frame buffer
256 (it can be made smaller); the map takes none.

## Contributing

Reports are welcome; code changes are made by the maintainer. See [CONTRIBUTING.md](CONTRIBUTING.md).

## License

MIT, see [LICENSE](LICENSE).

MODBUS is a registered trademark of the Modbus Organization. This project is an independent
implementation of the published protocol and is not certified or endorsed by it.
