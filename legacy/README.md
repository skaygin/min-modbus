# min-modbus

Modbus RTU/ASCII slave (server) for Arduino, written in 2016.

Kept here as it was, for reference. Files: `Modbus.h`, `Modbus.cpp`.

MODBUS is a registered trademark of the Modbus Organization. This code is
not certified by it.

## Usage

See `examples/BasicRegisters/BasicRegisters.ino`. The register map is a chain
of `Modbus.Handle...` helper calls inside the `readRegister` and
`writeRegister` callbacks.
