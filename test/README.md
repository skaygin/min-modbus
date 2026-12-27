# Tests

What is here:

- `test_unit/`: desktop tests of everything that needs no hardware, run with
  `pio test -e native`. They need a C++ compiler for the computer itself (`g++`) on the PATH.
  There is no library code yet, so the two tests there show only that the desktop build works.
- `native/`: the small part of the Arduino API that the desktop tests are built with, taken
  from MinShell. See [native/README.md](native/README.md).
- `TesterStream.h`: a `Stream` for tests, which the code under test reads from and writes to.

Planned, each with the code that needs it:

- `test_board/`: only what a desktop cannot show.
- `footprint/`: flash and RAM sketches for Uno and Mega, with a baseline that CI compares.
- A Modbus client that is not our own code, pymodbus at a fixed version, driving the desktop
  build and boards, so the library is not tested only against its own idea of the protocol.
  Damaged frames, which pymodbus cannot send, are written by the tests themselves. These tests
  come with the ASCII endpoint, the first code that answers a request.
