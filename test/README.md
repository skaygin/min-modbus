# Tests

What is here:

- `test_unit/`: desktop tests of everything that needs no hardware, run with
  `pio test -e native`. They need a C++ compiler for the computer itself (`g++`) on the PATH.
  So far the register map, and that the desktop build itself works.
- `native/`: the small part of the Arduino API that the desktop tests are built with, taken
  from MinShell. See [native/README.md](native/README.md).
- `TesterStream.h`: a `Stream` for tests, which the code under test reads from and writes to,
  with room for the longest ASCII frame.

- `MapTests.h`: the tests of the register map, run by both `test_unit/` and `test_board/`.
- `RequestTests.h`: the tests of the request code, with the request and response examples of
  the specification. Run by `test_unit/`, and by `test_board/` on a Mega.
- `AsciiTests.h`: the tests of the ASCII endpoint: characters in, characters out. Run by
  `test_unit/`, and by `test_board/` on a Mega.
- `RtuTests.h`: the tests of the RTU endpoint: bytes in, time passes, bytes out. On the
  desktop the tests stop the clock and move it; on a Mega `delay()` waits.
- `DirectionTests.h`: the tests of `poll(direction)` of both endpoints, for an RS-485 line:
  when the function that switches the transceiver is called.
- `test_board/`: tests on a board, `pio test -e uno`, `-e mega` or `-e esp32dev`. The map
  tests, because flash, RAM and EEPROM are stand-ins on the desktop; EEPROM bytes 16 to 23 are
  written and put back (on an ESP32 they are also committed and read again from flash). The
  request, ASCII and RTU tests need about 6.5 KB of RAM and are left out on an Uno.
- `footprint/`: flash and RAM sketches for Uno and Mega, with a baseline that CI compares. See
  [footprint/README.md](footprint/README.md).

- `server/` and `pymodbus/`: a desktop program that serves a map over a TCP socket with ASCII
  or RTU framing, and the tests that drive it with pymodbus, a Modbus client that is not our
  own code, at a fixed version. Damaged frames, which pymodbus cannot send, are written by the
  tests themselves. See [pymodbus/README.md](pymodbus/README.md).
- `device/`: the same device as a sketch for a Mega or a classic ESP32, which the pymodbus
  tests drive over the board's serial port.

Planned, each with the code that needs it:

- The tests on an RS-485 line.
