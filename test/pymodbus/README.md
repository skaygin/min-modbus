# Tests with pymodbus

The library on the desktop, answering a Modbus client that is not our own code. They are here
so that the library is not tested only against its own idea of the protocol.

- `test/server/` is a desktop program: the library and the Arduino stand-in of `test/native/`,
  with a `ModbusAscii` endpoint on a TCP connection in place of a serial port. Its header says
  which device it serves. It listens on 127.0.0.1 only, on a free port that it prints.
- `test_client.py` drives it with [pymodbus](https://github.com/pymodbus-dev/pymodbus), at the
  version fixed in `requirements.txt`: every function code the library has, the exception
  codes, the longest requests, unit addresses and broadcast.
- `test_frames.py` sends what pymodbus cannot: frames with a wrong LRC, cut short, too long or
  with other damage, and requests that a correct client does not make. It writes the characters
  itself and compares the characters that come back.
- `harness.py` starts and stops the server and holds the frame writer.

What is expected is taken from the specifications as distilled in `docs/reference/`, and each
test names the place.

## Use

From the repository root, with Python 3.11 or later and a C++ compiler (`g++`) on the PATH:

```sh
pio run -e server                                # build the server
pip install -r test/pymodbus/requirements.txt    # once; a virtual environment is a good place
python -m unittest discover -s test/pymodbus -v
```

The tests start the server themselves and stop it at the end. They take about ten seconds,
most of it waiting to see that a damaged frame is not answered.

## What they do not show

The connection is a TCP socket, so nothing here says anything about a serial port: the
character format (7 data bits, even parity), the speed, or how a board keeps up. That is
tested on a board. CI runs these tests on Linux; the Windows half of the server's socket code
is run only on a developer's machine.
