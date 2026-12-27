# Footprint sketches

Nine small sketches that measure what MinModbus costs in flash and RAM on an Arduino Uno and an Arduino Mega. Each map sketch is a server on `Serial` and is built twice: as `map1` to `map5` with a Modbus ASCII endpoint (`ModbusAscii`), and as `rtu1` to `rtu5` with a Modbus RTU endpoint (`ModbusRtu`); `sketches/endpoint.h` holds the difference. Together the maps are the reference device that the table design was measured with.

| Sketch | What it contains |
|---|---|
| `bare` | empty `setup`/`loop` |
| `serial` | serial echo, no Modbus (the comparison point) |
| `map1` | holding registers: one entry of 8 RAM words |
| `map2` | plus a second entry of 8 RAM words (what one more entry costs) |
| `map3` | holding registers with every kind of entry: plus 8 RAM bytes, a 32-bit variable high word first, 16 EEPROM bytes, 4 EEPROM words and a function entry of 2 registers |
| `map4` | all four tables: plus input registers (3 constants in flash, 4 RAM words), coils (8 RAM bits, one function coil that drives the LED) and discrete inputs (8 RAM bits) |
| `map5` | a device that is only read: the input registers of `map4` and nothing else |
| `both` | `map1` with both endpoints on the same port and one frame buffer between them, the mode read from EEPROM (what the second framing costs) |
| `rs485` | `map1` in RTU with a function that switches an RS-485 transceiver by writing the port register (what RS-485 costs) |

`baseline.csv` holds the reference sizes in bytes: flash = `.text` + `.data`, RAM = `.data` + `.bss` (static RAM only; the stack is not counted). A map sketch's figures include the device's own variables and, in `map4`, `digitalWrite` and `digitalRead`.

The sketches are built, not run: the sizes say nothing about whether a sketch answers a request.

## Use

From the repository root:

```sh
pio run -d test/footprint                 # build all twenty-eight builds
python test/footprint/sizes.py            # print sizes and the difference from baseline.csv
```

`sizes.py` exits with an error when any size differs from `baseline.csv`. CI runs both commands on every pull request, so a change that alters the footprint fails until the table is updated.

When a change in size is intended:

```sh
python test/footprint/sizes.py --update   # write the new sizes to baseline.csv
```

Commit `baseline.csv` together with the change, so the pull request shows the size difference.

The AVR toolchain versions are pinned in `platformio.ini` so that sizes match on every machine. Changing the pins belongs in a branch of its own, with `baseline.csv` updated in the same commit.
