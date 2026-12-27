# Plan

The order of work from the decisions to the first release. The decisions themselves, with their
reasons, are in [DECISIONS.md](DECISIONS.md); this page says what is done next and what each step
waits for. It is updated when a step is finished or the order changes.

## Where the project is

- Decided and written down: scope, platforms, transports, function codes, the table design, the
  test client, the change and release process.
- Written: the register map (entries, handlers, the lookup of one address), the request code
  (a request PDU in, the response PDU out) and the ASCII endpoint, with tests on the desktop.
  Not written: the RTU and TCP endpoints.
- Tested against a client that is not our own code: the request code and the ASCII endpoint,
  on the desktop, with pymodbus 3.17.0 over a TCP socket.
- Run on a board: the on-board tests (`test/test_board/`) on an Arduino Mega 2560, 2026-12-27,
  32 of 32 passed: the map on real flash, RAM and EEPROM, the request code and the ASCII
  endpoint on a test stream.
- Not run on a board: the on-board tests on an Uno, and any Modbus frame over a serial port.
- Measured: the footprint sketches (`test/footprint/`). On an Uno an ASCII server costs 1392
  bytes of flash over a serial echo with one entry of holding registers, 3024 with all four
  tables and every kind of entry, and 1128 for a device that is only read; 263 bytes of RAM
  for the endpoint, none for the map.

## Steps

### 1. Comparison builds (done)

Done on 2026-12-27; built, not run on a board. With the chosen table design the measuring code
is the smallest at each of the five maps of the reference device, by 1190 to 2154 bytes of
flash on an Uno against the smallest of the three. The three libraries are RTU and the
measuring code is ASCII, so the figures are not like for like until the RTU endpoint exists;
they are measured again with the footprint sketches before the README shows any. The library
itself, measured with the footprint sketches, is 120 to 224 bytes larger than the measuring
code was (an endpoint object in place of one static endpoint, and the cases the tests asked
for), so the distance to the three is 966 to 1950 bytes, still ASCII against RTU.

The reference device of the table measurements, built for an Uno with three existing libraries:
CMB27/ModbusRTUSlave, yaacov/ArduinoModbusSlave and nanoMODBUS. The aim is to know where the
design stands in flash and RAM before library code is written, and to have the numbers the
README will later show. Measuring code only; it does not go into the package.

### 2. A way to run code

- Done: the desktop test shim, a small stand-in for the Arduino core taken from MinShell, so
  that everything that needs no hardware is tested on a desktop and in CI.
- Done: the pymodbus tests: the desktop build answers requests from pymodbus at a fixed
  version, over a TCP socket carrying ASCII frames at first. Damaged frames are written by the
  tests themselves.

### 3. The library, ASCII first

In small branches, each with its unit tests:

1. Done, run on a Mega: the map: entries, the handlers for flash, RAM and EEPROM, the
   lookup of one address. `pio test -e uno` (or `-e mega`) runs its tests on a board.
2. Done, run on a Mega: the request code: reading and writing bits and words, the
   exception codes, the write check. Its tests use the examples of the specification. On a
   board they run on a Mega; an Uno has too little RAM for the test device.
3. Done, run on a Mega with a test stream, not yet over a serial port: the ASCII endpoint
   (`ModbusAscii`): frame reading, LRC, the address, broadcast.
4. Done, built and not run: the footprint sketches (`test/footprint/`), the five maps of the
   reference device as ASCII servers, with a baseline that CI compares.
5. Done: the pymodbus tests (`test/pymodbus/`) against a desktop program that serves a map
   over a TCP socket (`test/server/`), with raw frames for what pymodbus cannot send.
6. Function 43/14, Read Device Identification, as an optional part.

With them, as each becomes possible: the ESP32 build job in CI, the first example.

### 4. Boards

1. ASCII on an Uno or Mega, driven by pymodbus over the serial port.
2. The RTU endpoint. Its frame end is a silence on the line, which a polled `Stream` sees only as
   well as the loop allows, so it is written with a board on the desk. RS-485 direction control
   belongs here.
3. ESP32: the same tests, and how EEPROM writes are committed.
4. The TCP endpoint, on a `Client`.
5. The faster table walker as a build option.

Each of these is finished when it has run on hardware, not when the desktop tests pass.

### 5. Towards the first release

1. Examples, `keywords.txt`, the guide and the API pages.
2. `legacy/` is removed; the lint job goes into CI.
3. The repository is made public. From then on every change goes by pull request.
4. The release, by [RELEASING.md](RELEASING.md). It has all three transports.

## Not planned for the first release

Function codes 22 and 23, the serial diagnostics (07, 08, 11, 12, 17), a client, a gateway and
TLS. The reasons are in [DECISIONS.md](DECISIONS.md).
