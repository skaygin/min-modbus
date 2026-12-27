# Tests with pymodbus

The library on the desktop, answering a Modbus client that is not our own code. They are here
so that the library is not tested only against its own idea of the protocol.

- `test/server/` is a desktop program: the library and the Arduino stand-in of `test/native/`,
  with a `ModbusAscii` and a `ModbusRtu` endpoint on a TCP connection in place of a serial
  port; an argument says which of the two it polls. `DeviceMap.h` there says which device it
  serves. It listens on 127.0.0.1 only, on a free port that it prints.
- `test_client.py` drives it with [pymodbus](https://github.com/pymodbus-dev/pymodbus), at the
  version fixed in `requirements.txt`: every function code the library has, the exception
  codes, the longest requests, unit addresses and broadcast. The same tests run in ASCII and
  in RTU framing.
- `test_frames.py` (ASCII) and `test_rtu_frames.py` (RTU) send what pymodbus cannot: frames
  with a wrong LRC or CRC, cut short, too long or with other damage, frames without a silence
  between them, and requests that a correct client does not make. They write the bytes
  themselves and compare the bytes that come back.
- `harness.py` starts and stops the servers and holds the frame writers.
- `test/device/` is the same device as a sketch for a Mega or a classic ESP32, for the tests on
  a board below.

What is expected is taken from the specifications as distilled in `docs/reference/`, and each
test names the place.

## Use

From the repository root, with Python 3.11 or later and a C++ compiler (`g++`) on the PATH:

```sh
pio run -e server                                # build the server
pip install -r test/pymodbus/requirements.txt    # once; a virtual environment is a good place
python -m unittest discover -s test/pymodbus -v
```

The tests start the servers themselves and stop them at the end. They take about half a
minute, most of it waiting to see that a damaged frame is not answered.

## On a board

The tests of `test_client.py` also run against a Mega or a classic ESP32 over its serial port,
at 19200 baud with even parity. Upload the device, then name the port and the framing:

```sh
pio run -e mega_rtu -t upload                    # or -e mega_ascii, -e esp32_rtu, -e esp32_ascii
MINMODBUS_PORT=COM3 MINMODBUS_FRAMING=rtu python -m unittest discover -s test/pymodbus -v
```

(`/dev/ttyACM0` or the like on Linux; `ascii` for the other build.) The tests that need the
desktop server are skipped, and so is the EEPROM test, so that the board's EEPROM is left as
it is. The sketch stays on the board afterwards.

## What they do not show

On the desktop the connection is a TCP socket, so those runs say nothing about a serial port:
the character format, the speed, or how a board keeps up. The runs on a board show that for
two boards (a Mega and a classic ESP32), one speed and a USB serial port; an RS-485 line with a direction pin is not tested.
CI runs the desktop tests on Linux; the Windows half of the server's socket code and the board
are run only on a developer's machine.
