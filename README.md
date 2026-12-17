# MinModbus

A Modbus device (server) library for Arduino boards that is meant to stay small.

**Status: work in progress, not usable yet.** The library is being rewritten from a 2016 slave
that ran in a product. Nothing is released. The first four commits of this repository hold that
old code as it was, and `legacy/` keeps it in the tree until the new code replaces it.

## The idea

The firmware describes its registers once, as a table in flash: an address range is backed by
constants in ROM, a variable in RAM, bytes in EEPROM or a function. The library walks the table
to answer requests, instead of the sketch writing its own address `switch`.

Planned, not decided or built:

- RTU and ASCII over any `Stream`; TCP over any `Client`.
- No heap; sizes chosen at build time; every part removable by not using it.
- AVR first, then ESP32.
- Measured flash and RAM figures, so that "small" is shown and not claimed.

## Contributing

Reports are welcome; code changes are made by the maintainer. See [CONTRIBUTING.md](CONTRIBUTING.md).

## License

MIT, see [LICENSE](LICENSE).

MODBUS is a registered trademark of the Modbus Organization. This project is an independent
implementation of the published protocol and is not certified or endorsed by it.
