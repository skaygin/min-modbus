# MinModbus

A small-footprint Modbus device (server) library for Arduino boards. Firmware describes its registers once, in tables in flash; the library reads requests from one or more `Stream` endpoints and answers them.

Originally a 2016 slave for AVR (RTU and ASCII). The project is being revived after a long pause, and is being rewritten as a library in the manner of its sibling, MinShell (https://github.com/skaygin/min-shell; the owner has it next to this repository, in `../min-shell`). Layout, build commands and conventions are added here as each is settled and verified.

## What the library is for

- **A register map as data.** Tables in flash, one for each Modbus table the device has, map address ranges to ROM constants, RAM variables, EEPROM or a function, instead of a chain of `if`s in the sketch.
- **Small footprint on AVR**, with no heap. RTU and ASCII over any `Stream`; TCP as a different frame header on a `Client`.
- **Several endpoints** serving the same map.

The serial endpoints are built and TCP is not; "Where things are today" below says what exists. The owner's working notes are in `.work/00-HANDOFF.md`, which is not in git.

## Design priority: small footprint

Small flash and RAM use is the defining property of this library and comes before convenience, generality and elegance. The same rules as MinShell apply:

- No heap use at runtime, no `String`, no STL, no exceptions or RTTI.
- Fixed-size static buffers, sized by `MODBUS_*` build flags.
- Tables and texts stay in flash (`PROGMEM`, `F()`).
- Platform differences are resolved at compile time. Supporting a new platform must cost nothing on AVR.
- Do not add a feature, abstraction, virtual call or dependency without stating its flash and RAM cost on an AVR build. Optional features must be removable by not including or not registering them.
- If something looks awkward, assume it may be a size trade-off and ask before "cleaning it up".

## How we work

The owner is in charge; Claude assists.

- **Plan first.** For anything beyond a small fix, write a short plan and wait for approval before changing code.
- **Decisions belong to the owner.** API, naming, layout, platform scope and trade-offs are proposed, not chosen. Once made, they are recorded in `docs/DECISIONS.md` so later sessions do not reopen them.
- **Small, reviewable changes.** One topic per branch, named `type/slug` as in MinShell (`feat/`, `fix/`, `chore/`, `docs/`, `test/`), small enough to read as a whole. The owner reviews and pushes it, opens the pull request and squash-merges it; CI must be green first.
- **Hardware is the final test.** Desktop tests passing is not proof for code that touches pins, memory, storage or frame timing; such a change is done when the owner has run it on a board.
- **The owner releases.** Version numbers, tags and publishing are the owner's steps.
- **Say what was verified.** Separate what was checked from what was assumed, and say when something was not run. Protocol facts come from the Modbus specifications, not from memory.

## Rules

1. **Never push to a remote** unless the owner asks for that push in the current session. Local commits, branches and tags are fine. (`.claude/settings.json` also denies `git push`.)
2. **No co-author trailer** in commit messages, and no other AI attribution lines.
3. **Commit identity** is the owner's GitHub noreply address, already set in the repository. Never write another email address into a commit, a file or a manifest.
4. **Stay inside this repository.** Do not create, change or delete anything outside it. Use `.work/` (git-ignored) for notes, downloads and scratch files. Editing `.gitignore` is allowed.
5. **Use subagents and skills** for reading, summarising and routine work, on Opus, Sonnet or Haiku. Reserve the most capable model for critical or architectural decisions.
6. **Ask before hard-to-reverse or outward-facing steps**: restructuring the repo, renaming the library, rewriting history, anything that touches a registry or the GitHub repository settings.
7. **Nothing from the product the 2016 code was written for** goes into this repository: no names, details or source. Examples are generic.

## Current state

If `.work/00-HANDOFF.md` exists, read it first. It holds the assessment of the project, the decisions made so far, the open ones, and the planned order of work.

## Where things are today

- `legacy/`: the 2016 slave (`Modbus.h`, `Modbus.cpp`) and its example, as they were in the first four commits of the history. It is reference material and is removed once the new code has replaced it. It is not part of the package.
- `src/`: `MinModbus.h` and, in `src/modbus/`, `ModbusVersion.h`, `ModbusCommon.h` (result and exception codes, `MODBUS_FRAME_SIZE`), `ModbusMap.h/.cpp` (the register map: entries, handlers, the lookup of one address) `ModbusRequest.h/.cpp` (`ModbusMap`, the four tables of a device, and `modbusRequest`, which turns a request PDU into the response) `ModbusAscii.h/.cpp` and `ModbusRtu.h/.cpp` (the ASCII and RTU endpoints on a `Stream`; the sketch gives an endpoint its frame buffer, so the two can share one; `poll(direction)` takes a function of the sketch that switches an RS-485 transceiver, and the library touches no pin). No TCP yet. On a Mega (2026-12-27) the on-board tests have run (43 of 43), and pymodbus has driven the board over its USB serial port in RTU and ASCII at 19200 baud; the same on a classic ESP32 (42 of 42; `-e esp32dev`, device `-e esp32_rtu` or `-e esp32_ascii`). Nothing has run on an Uno, an ESP32-S3 or an ESP32-C3. On ESP32 the EEPROM entries leave `EEPROM.begin()` and `EEPROM.commit()` to the sketch.
- Package manifests: `library.json` and `library.properties`, version 0.0.0 (nothing released). The version is in four places (both manifests, `src/modbus/ModbusVersion.h`, the newest dated `CHANGELOG.md` heading); `python tools/check_version.py` checks them.
- `platformio.ini`: copied from MinShell and renamed. `pio test -e native` runs the desktop unit tests in `test/test_unit/` on the Arduino stand-in in `test/native/`, which is MinShell's; it needs `g++` on the PATH. `pio test -e uno -e mega --without-uploading --without-testing` compiles the on-board test (`test/test_board/`); `pio test -e mega` runs it on a board. `pio test -e esp32dev` does the same on a classic ESP32; the S3 and C3 environments compile and have not run. `test/footprint/` is a project of its own with the footprint sketches (the five maps of the reference device as ASCII and as RTU servers, one sketch with both and one with RS-485, for Uno and Mega): `pio run -d test/footprint`, then `python test/footprint/sizes.py` compares the sizes with `baseline.csv` (`--update` rewrites it). `pio run -e server` builds the desktop server of `test/server/` (the ASCII and RTU endpoints on a TCP socket), and `python -m unittest discover -s test/pymodbus` drives it with pymodbus 3.17.0 (fixed in `test/pymodbus/requirements.txt`; Python 3.11 or later) and with raw frames. `pio run -e mega_rtu -t upload` (or `-e mega_ascii`) puts the same device on a Mega (`test/device/`), and the same tests drive it over the serial port with `MINMODBUS_PORT` and `MINMODBUS_FRAMING` set (`test/pymodbus/README.md`). `test/README.md` says what is planned.
- CI: `.github/workflows/ci.yml` checks the version, runs the unit tests and the pymodbus tests, compiles for Uno, Mega and a classic ESP32 and checks the footprint sizes; its header says when the other jobs are added. Issue forms: `.github/ISSUE_TEMPLATE/`.
- Documents: `README.md`, `docs/DECISIONS.md`, `docs/PLAN.md` (the order of work; update it when a step is finished), `docs/VERSIONS.md`, `docs/RELEASING.md` (the release procedure, after MinShell's; not tried here yet), `CHANGELOG.md`, `CONTRIBUTING.md`.
- `.work/reference/` (not in git, the owner's working notes): the Modbus reference distilled from the standards (Application Protocol V1.1b3, Serial Line V1.02, TCP guide V1.0b, TCP Security, PI-MBUS-300 and secondary sources). Start at `00-MODBUS-REFERENCE.md`. In code, tests and documents cite the specification and its section, not these notes. The standards themselves are not in git either.
- Not yet present, to be added when there is something for them: `docs/GUIDE.md`, `Doxyfile` and the docs workflow, the ESP32 workflow, `keywords.txt`, `examples/` and `extras/`.
