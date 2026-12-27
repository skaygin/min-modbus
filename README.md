# MinModbus

A Modbus server library for Arduino boards that is meant to stay small. On a serial line, a
server is the device that the serial specification calls a slave.

**Status: work in progress, not usable yet.** The library is being rewritten from 2016 code
that ran in a product. Nothing is released. The first four commits of this repository hold that
old code as it was, and `legacy/` keeps it in the tree until the new code replaces it.

## The idea

The firmware describes its registers once, as tables in flash, one for each Modbus table it has
(coils, discrete inputs, input registers, holding registers). In a table, an address range is
backed by constants in ROM, a variable in RAM, bytes in EEPROM or a function. The library walks
the tables to answer requests, instead of the sketch writing its own address `switch`.

Planned, not built yet:

- ASCII first, then RTU, over any `Stream`; TCP over any `Client` later.
- No heap; sizes chosen at build time; every part removable by not using it.
- AVR and ESP32.
- Measured flash and RAM figures, so that "small" is shown and not claimed.

## Contributing

Reports are welcome; code changes are made by the maintainer. See [CONTRIBUTING.md](CONTRIBUTING.md).

## License

MIT, see [LICENSE](LICENSE).

MODBUS is a registered trademark of the Modbus Organization. This project is an independent
implementation of the published protocol and is not certified or endorsed by it.
