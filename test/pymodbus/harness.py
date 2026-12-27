"""Starts and stops the desktop server (test/server) for the tests, and talks to it in raw frames.

The server is built with `pio run -e server`. Another program can be named in the environment
variable MINMODBUS_SERVER.

With the environment variable MINMODBUS_PORT set to a serial port (COM3, /dev/ttyACM0), the
tests that go through pymodbus talk to a board on that port instead (test/device), and the
tests that need the desktop server are skipped. MINMODBUS_BAUD is the baud rate, 19200 if it
is not set.
"""

import os
import socket
import subprocess
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
HOST = "127.0.0.1"
UNIT = 1  # the unit address of the server

SERIAL_PORT = os.environ.get("MINMODBUS_PORT")
SERIAL_BAUD = int(os.environ.get("MINMODBUS_BAUD", "19200"))
# The framing of the board on the serial port: "rtu" or "ascii" (MINMODBUS_FRAMING).
SERIAL_FRAMING = os.environ.get("MINMODBUS_FRAMING", "rtu")

_servers = {}  # framing -> (process, port)


def server_program():
    named = os.environ.get("MINMODBUS_SERVER")
    if named:
        return Path(named)
    exe = "program.exe" if os.name == "nt" else "program"
    return ROOT / ".pio" / "build" / "server" / exe


def start_server(framing="ascii"):
    """Starts the server for a framing ("ascii" or "rtu") once for the run; returns its port."""
    if framing in _servers and _servers[framing][0].poll() is None:
        return _servers[framing][1]
    program = server_program()
    if not program.exists():
        sys.exit(f"{program} is missing: build it with `pio run -e server`")
    process = subprocess.Popen([str(program), framing], stdout=subprocess.PIPE, text=True)
    line = process.stdout.readline().split()
    if len(line) != 2 or line[0] != "port":
        process.kill()
        sys.exit(f"{program} did not print its port")
    _servers[framing] = (process, int(line[1]))
    return _servers[framing][1]


def stop_server():
    """Stops every server that was started."""
    for process, _ in _servers.values():
        process.kill()
        process.wait()
        process.stdout.close()
    _servers.clear()


def lrc(data):
    """The LRC of the bytes: the two's complement of their sum (Serial Line V1.02, 2.5.2.2 and
    6.2.1; docs/reference/20-serial-line.md, section 4). Written here apart from the library
    and from pymodbus."""
    return (-sum(data)) & 0xFF


def crc(data):
    """The CRC of the bytes, low byte first as it is sent (Serial Line V1.02, 6.2.2, steps 1 to
    8; docs/reference/20-serial-line.md, section 3). Written here apart from the library and
    from pymodbus."""
    register = 0xFFFF
    for byte in data:
        register ^= byte
        for _ in range(8):
            carry = register & 1
            register >>= 1
            if carry:
                register ^= 0xA001
    return bytes([register & 0xFF, register >> 8])


def rtu_frame(unit, pdu):
    """The RTU frame of a PDU for a unit address."""
    body = bytes([unit]) + bytes(pdu)
    return body + crc(body)


def frame(unit, pdu):
    """The ASCII frame of a PDU for a unit address, as bytes."""
    body = bytes([unit]) + bytes(pdu)
    return b":" + (body + bytes([lrc(body)])).hex().upper().encode("ascii") + b"\r\n"


class RawLine:
    """A plain connection to the server: writes any characters, reads what comes back."""

    SILENCE = 0.3  # seconds without an answer that count as no answer

    def __init__(self, framing="ascii"):
        self.socket = socket.create_connection((HOST, start_server(framing)), timeout=3)
        self.socket.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)

    def close(self):
        self.socket.close()

    def send(self, text):
        self.socket.sendall(text if isinstance(text, bytes) else text.encode("ascii"))

    def read_frame(self, timeout=3.0):
        """One answer up to its line feed, as bytes; b"" if none came in time."""
        data = b""
        end = time.monotonic() + timeout
        while not data.endswith(b"\n"):
            left = end - time.monotonic()
            if left <= 0:
                break
            self.socket.settimeout(left)
            try:
                piece = self.socket.recv(1)
            except socket.timeout:
                break
            if not piece:
                break
            data += piece
        return data

    def read_bytes(self, quiet=0.2, timeout=3.0):
        """What comes back until nothing has come for `quiet` seconds: an RTU answer."""
        data = b""
        end = time.monotonic() + timeout
        while time.monotonic() < end:
            self.socket.settimeout(quiet)
            try:
                piece = self.socket.recv(1024)
            except socket.timeout:
                break
            if not piece:
                break
            data += piece
        return data

    def rtu(self, data):
        """Sends bytes as they are and returns the bytes that come back (b"" if none)."""
        self.socket.sendall(bytes(data))
        return self.read_bytes()

    def ask(self, text):
        """Sends characters and returns the answer frame as text ("" if there is none)."""
        self.send(text)
        return self.read_frame().decode("ascii")

    def silent(self, text):
        """Sends characters and returns True if nothing at all comes back."""
        self.send(text)
        return self.read_frame(self.SILENCE) == b""

    def request(self, pdu, unit=UNIT):
        """Sends a PDU in a correct frame and returns the PDU of the answer.

        The answer's frame is checked here: colon, upper-case hex digits, CR LF, the unit
        address and the LRC.
        """
        answer = self.ask(frame(unit, pdu))
        if not (answer.startswith(":") and answer.endswith("\r\n")):
            raise AssertionError(f"not a frame: {answer!r}")
        digits = answer[1:-2]
        if digits != digits.upper() or len(digits) % 2:
            raise AssertionError(f"not upper-case hex pairs: {answer!r}")
        data = bytes.fromhex(digits)
        if len(data) < 3 or data[0] != unit or sum(data) & 0xFF:
            raise AssertionError(f"wrong address or LRC: {answer!r}")
        return data[1:-1]


def exception(function, code):
    """The PDU of an exception response (Application Protocol V1.1b3, section 7)."""
    return bytes([function | 0x80, code])
