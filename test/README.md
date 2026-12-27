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
- `test_board/`: tests on a board, `pio test -e uno` or `-e mega`. The map tests, because flash,
  RAM and EEPROM are stand-ins on the desktop; EEPROM bytes 16 to 23 are written and put back.
  The request and ASCII tests need about 6.5 KB of RAM and are left out on an Uno.
- `footprint/`: flash and RAM sketches for Uno and Mega, with a baseline that CI compares. See
  [footprint/README.md](footprint/README.md).

Planned, each with the code that needs it:

- A Modbus client that is not our own code, pymodbus at a fixed version, driving the desktop
  build and boards, so the library is not tested only against its own idea of the protocol.
  Damaged frames, which pymodbus cannot send, are written by the tests themselves. These tests
  come with the ASCII endpoint, the first code that answers a request.
