"""Starts and stops the desktop server (test/server) for the tests, and talks to it in raw frames.

The server is built with `pio run -e server`. Another program can be named in the environment
variable MINMODBUS_SERVER.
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

_process = None
_port = None


def server_program():
    named = os.environ.get("MINMODBUS_SERVER")
    if named:
        return Path(named)
    exe = "program.exe" if os.name == "nt" else "program"
    return ROOT / ".pio" / "build" / "server" / exe


def start_server():
    """Starts the server once for the whole run and returns its port."""
    global _process, _port
    if _process is not None and _process.poll() is None:
        return _port
    program = server_program()
    if not program.exists():
        sys.exit(f"{program} is missing: build it with `pio run -e server`")
    _process = subprocess.Popen([str(program)], stdout=subprocess.PIPE, text=True)
    line = _process.stdout.readline().split()
    if len(line) != 2 or line[0] != "port":
        stop_server()
        sys.exit(f"{program} did not print its port")
    _port = int(line[1])
    return _port


def stop_server():
    global _process
    if _process is not None:
        _process.kill()
        _process.wait()
        _process.stdout.close()
        _process = None


def lrc(data):
    """The LRC of the bytes: the two's complement of their sum (Serial Line V1.02, 2.5.2.2 and
    6.2.1; docs/reference/20-serial-line.md, section 4). Written here apart from the library
    and from pymodbus."""
    return (-sum(data)) & 0xFF


def frame(unit, pdu):
    """The ASCII frame of a PDU for a unit address, as bytes."""
    body = bytes([unit]) + bytes(pdu)
    return b":" + (body + bytes([lrc(body)])).hex().upper().encode("ascii") + b"\r\n"


class RawLine:
    """A plain connection to the server: writes any characters, reads what comes back."""

    SILENCE = 0.3  # seconds without an answer that count as no answer

    def __init__(self):
        self.socket = socket.create_connection((HOST, start_server()), timeout=3)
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
