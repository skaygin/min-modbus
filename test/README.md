# Tests

Nothing is here yet. The plan, to be settled with the first design:

- `test_unit/`: desktop tests of everything that needs no hardware, run with `pio test -e native`
  on the small Arduino shim that MinShell has in `test/native/` (not copied yet).
- `test_board/`: only what a desktop cannot show.
- `footprint/`: flash and RAM sketches for Uno and Mega, with a baseline that CI compares.
- A Modbus client that is not our own code, pymodbus at a fixed version, driving the desktop
  build and boards, so the library is not tested only against its own idea of the protocol.
  Damaged frames, which pymodbus cannot send, are written by the tests themselves.

`platformio.ini` is already set up for this layout (`src_dir = test`), but has not been run:
there is no test to run.
