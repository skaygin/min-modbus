# Changelog

Versions follow [semantic versioning](https://semver.org/). While the version is below 1.0.0,
a new minor version may change the interface; what a version number promises is in
[docs/VERSIONS.md](https://github.com/skaygin/min-modbus/blob/main/docs/VERSIONS.md).

## 0.1.0 (unreleased)

Nothing is released yet. The manifests say 0.0.0 until the first release.

- The repository is set up after the layout of MinShell: documents, package manifests, issue
  forms, a version check and a build configuration. The 2016 code is kept in `legacy/` and is
  replaced as the new library is written.
- The register map: tables of entries in flash (`MODBUS_RAM_WORDS`, `MODBUS_ROM_WORDS`,
  `MODBUS_EEPROM_WORDS`, `MODBUS_FUNCTION` and others) with a handler behind each entry.
- The request code for function codes 01 to 06, 15 and 16: a `ModbusMap` names the four tables
  of a device, and a table brings only the code it needs. A write of several items is checked
  as a whole before anything is written.
- `ModbusAscii`: a Modbus ASCII server on a `Stream`, with the unit address, broadcast for
  function codes 05, 06, 15 and 16. The sketch gives it its frame buffer, an array of
  `MODBUS_FRAME_SIZE` bytes, so that two endpoints of which only one is used can share one.
- `ModbusRtu`: a Modbus RTU server on a `Stream`. A frame ends when the line has been silent
  for the time given to the constructor, `MODBUS_RTU_SILENCE(baud)`. It takes its frame buffer
  from the sketch as `ModbusAscii` does. Run on a Mega over its USB serial port, as is
  `ModbusAscii`.
- RS-485: `poll(direction)` of both endpoints calls a function of the sketch to switch the
  transceiver to sending before an answer and back after it. The library touches no pin. Not
  tried on an RS-485 line yet.
- ESP32: the library builds for it, and the EEPROM entries exist there. The sketch calls
  `EEPROM.begin()` and, after a request, `EEPROM.commit()`; the library does not commit. Run
  on a classic ESP32 over its USB serial port, in RTU and in ASCII.
