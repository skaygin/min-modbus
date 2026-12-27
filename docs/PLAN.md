# Plan

The order of work from the decisions to the first release. The decisions themselves, with their
reasons, are in [DECISIONS.md](DECISIONS.md); this page says what is done next and what each step
waits for. It is updated when a step is finished or the order changes.

## Where the project is

- Decided and written down: scope, platforms, transports, function codes, the table design, the
  test client, the change and release process.
- Written: the register map (entries, handlers, the lookup of one address), the request code
  (a request PDU in, the response PDU out) and the ASCII and RTU endpoints, with tests on the
  desktop, and `poll(direction)` for an RS-485 line. Not written: the TCP endpoint.
- Tested against a client that is not our own code: the request code and both endpoints, on
  the desktop, with pymodbus 3.17.0 over a TCP socket.
- Run on a board, an Arduino Mega 2560, 2026-12-27: the on-board tests (`test/test_board/`),
  43 of 43, with the map on real flash, RAM and EEPROM and the endpoints on a test stream; and
  pymodbus driving the board over its USB serial port at 19200 baud, in RTU (8E1) and in ASCII
  (7E1), 16 of 16 each, three runs each.
- Run on a classic ESP32 (an esp32dev board, Arduino-ESP32 3.3.12), 2026-12-27: the on-board
  tests, 42 of 42, with the EEPROM entries committed and read again from flash; and pymodbus
  over the USB serial port at 19200 baud, in RTU and in ASCII, 16 of 16 each, three runs each.
- Not run: an Uno, an ESP32-S3 or -C3 (built only), another baud rate, an RS-485 line with a
  transceiver.
- Measured: the footprint sketches (`test/footprint/`). On an Uno an RTU server costs 1444
  bytes of flash over a serial echo with one entry of holding registers, 3076 with all four
  tables and every kind of entry, and 1180 for a device that is only read; an ASCII server 16
  bytes less; both framings in one sketch 2094 with one entry; RS-485 28 more with the port
  register. RAM: the frame buffer of 256
  bytes, 17 for an RTU endpoint and 10 for an ASCII one, none for the map.

## Steps

### 1. Comparison builds (done)

Done on 2026-12-27; built, not run on a board. With the chosen table design the measuring code
is the smallest at each of the five maps of the reference device, by 1190 to 2154 bytes of
flash on an Uno against the smallest of the three. The three libraries are RTU and the
measuring code is ASCII, so the figures are not like for like until the RTU endpoint exists;
they are measured again with the footprint sketches before the README shows any. The library
itself, measured with the footprint sketches, is larger than the measuring code was (an
endpoint object in place of one static endpoint, the frame buffer given by the sketch, and
the cases the tests asked for). With the RTU endpoint the comparison is like for like: on an
Uno the library is 914 to 1898 bytes of flash smaller than the smallest of the three at each
of the five maps. Built, and for the three libraries not run.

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

With them, as each becomes possible: the first example. The ESP32 build job is in CI.

### 4. Boards

1. Done on a Mega: ASCII driven by pymodbus over the serial port.
2. Done on a Mega, over its USB serial port: the RTU endpoint (`ModbusRtu`). Its frame end is
   a silence on the line, which a polled `Stream` sees only as well as the loop allows.
   RS-485 direction control is written (`poll(direction)`, a function of the sketch) and
   tested for when it is called; it has not been on an RS-485 line.
3. Done on a classic ESP32: the same tests. The sketch commits EEPROM writes
   ([DECISIONS.md](DECISIONS.md)).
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
