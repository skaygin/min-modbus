"""The desktop server, in RTU framing, given frames that pymodbus cannot send.

The bytes are written here (harness.py). What is expected comes from "MODBUS over Serial Line"
V1.02, section 2.5.1, as distilled in docs/reference/20-serial-line.md (section 3, RTU mode;
section 1, addresses and broadcast), and from the header of src/modbus/ModbusRtu.h where the
device decides. The requests themselves, their limits and exceptions, do not depend on the
framing and are tested in test_frames.py.

The CRCs in the literal frames were computed with the steps of section 6.2.2 (harness.crc) and
again with pymodbus; the specification's own example, 02 07 with the CRC bytes 41 12, is
checked first.

The server ends a frame after 50 ms of silence (test/server/main.cpp).
"""

import time
import unittest

from pymodbus.framer import FramerRTU

import harness
from harness import crc, rtu_frame

READ = bytes.fromhex("010302000001") + bytes.fromhex("85B2")  # reads holding register 0x0200
CLEAR = bytes.fromhex("010602000000") + bytes.fromhex("8872")  # writes 0 to it
READ_ZERO = bytes.fromhex("0103020000") + bytes.fromhex("B844")  # the answer to READ then

SILENCE = 0.05  # seconds: what the server takes as the end of a frame


def tearDownModule():
    harness.stop_server()


@unittest.skipIf(harness.SERIAL_PORT, "needs the desktop server")
class RtuFrameTests(unittest.TestCase):
    def setUp(self):
        self.line = harness.RawLine("rtu")
        self.assertEqual(CLEAR, self.line.rtu(CLEAR))

    def tearDown(self):
        self.line.close()

    def dropped(self, data):
        """Nothing comes back, and the next good request is answered."""
        self.assertEqual(b"", self.line.rtu(data), bytes(data).hex())
        self.assertEqual(READ_ZERO, self.line.rtu(READ))

    def test_crc(self):
        # the example of the specification (6.2.2): 02 07 has the CRC bytes 41 12
        self.assertEqual(bytes.fromhex("4112"), crc(bytes.fromhex("0207")))
        # the literal frames of this file, and pymodbus, agree with it
        for data in (READ, CLEAR, READ_ZERO):
            self.assertEqual(data[-2:], crc(data[:-2]))
            self.assertEqual(int.from_bytes(data[-2:], "big"), FramerRTU.compute_CRC(data[:-2]))

    def test_request_and_answer(self):
        self.assertEqual(READ_ZERO, self.line.rtu(READ))
        # a write of one register is answered with the request itself
        write = rtu_frame(1, [0x06, 0x02, 0x00, 0x12, 0x34])
        self.assertEqual(write, self.line.rtu(write))
        self.assertEqual(rtu_frame(1, [0x03, 0x02, 0x12, 0x34]), self.line.rtu(READ))
        # an exception: no register at 0x5555; function code 0x41 does not exist here
        self.assertEqual(rtu_frame(1, [0x83, 0x02]), self.line.rtu(rtu_frame(1, [0x03, 0x55, 0x55, 0x00, 0x01])))
        self.assertEqual(rtu_frame(1, [0xC1, 0x01]), self.line.rtu(rtu_frame(1, [0x41])))

    def test_wrong_crc(self):
        self.dropped(READ[:-1] + bytes([READ[-1] ^ 0x01]))
        self.dropped(READ[:-2] + READ[:-3:-1])  # the two CRC bytes exchanged
        self.dropped(READ[:-2] + b"\x00\x00")
        # a changed data byte under the old CRC
        self.dropped(READ[:5] + b"\x02" + READ[6:])

    def test_short_and_cut_frames(self):
        self.dropped(b"\x01")
        self.dropped(b"\x01\x03")
        self.dropped(b"\x01\x03\x02")
        self.dropped(READ[:-2])
        self.dropped(READ[:-1])

    def test_frames_need_a_silence_between_them(self):
        # two requests in one piece are one frame, and not a good one
        self.dropped(READ + READ)
        # with a silence between them both are answered
        self.line.send(READ)
        time.sleep(4 * SILENCE)
        self.assertEqual(READ_ZERO + READ_ZERO, self.line.rtu(READ))

    def test_frame_in_pieces(self):
        # pauses shorter than the silence do not end the frame
        for byte in READ[:-1]:
            self.line.send(bytes([byte]))
            time.sleep(SILENCE / 10)
        self.assertEqual(READ_ZERO, self.line.rtu(READ[-1:]))
        # a pause longer than the silence does: two pieces, both dropped
        self.line.send(READ[:4])
        time.sleep(4 * SILENCE)
        self.dropped(READ[4:])

    def test_longest_frames(self):
        # 256 bytes, the longest of the specification, are received whole: function code 0x41
        # with 252 bytes of data is answered with exception 01
        longest = rtu_frame(1, bytes([0x41]) + bytes(252))
        self.assertEqual(256, len(longest))
        self.assertEqual(rtu_frame(1, [0xC1, 0x01]), self.line.rtu(longest))
        # 257 bytes do not fit the buffer: dropped, though the CRC is right (16 with 124 registers)
        self.dropped(rtu_frame(1, bytes([0x10, 0x40, 0x00, 0x00, 0x7C, 0xF8]) + bytes(248)))
        self.dropped(rtu_frame(1, bytes([0x10]) + bytes(400)))
        # 16 with 123 registers is the longest request there is
        request = bytes([0x10, 0x40, 0x00, 0x00, 0x7B, 0xF6]) + bytes(246)
        self.assertEqual(rtu_frame(1, request[:5]), self.line.rtu(rtu_frame(1, request)))

    def test_other_addresses(self):
        for unit in (2, 0x11, 247, 248, 255):
            self.dropped(rtu_frame(unit, [0x03, 0x02, 0x00, 0x00, 0x01]))

    def test_broadcast(self):
        # writes are carried out and not answered
        self.dropped(rtu_frame(0, [0x06, 0x02, 0x01, 0x11, 0x11]))
        self.dropped(rtu_frame(0, [0x10, 0x02, 0x02, 0x00, 0x02, 0x04, 0x22, 0x22, 0x33, 0x33]))
        self.dropped(rtu_frame(0, [0x05, 0x00, 0x00, 0xFF, 0x00]))
        self.dropped(rtu_frame(0, [0x0F, 0x00, 0x01, 0x00, 0x03, 0x01, 0x05]))
        self.assertEqual(
            rtu_frame(1, [0x03, 0x06, 0x11, 0x11, 0x22, 0x22, 0x33, 0x33]),
            self.line.rtu(rtu_frame(1, [0x03, 0x02, 0x01, 0x00, 0x03])),
        )
        self.assertEqual(rtu_frame(1, [0x01, 0x01, 0x0B]), self.line.rtu(rtu_frame(1, [0x01, 0x00, 0x00, 0x00, 0x04])))
        # a broadcast that would only be refused is not answered either
        self.dropped(rtu_frame(0, [0x06, 0x55, 0x55, 0x00, 0x01]))
        # reads are not for broadcast
        self.dropped(rtu_frame(0, [0x03, 0x02, 0x00, 0x00, 0x01]))


if __name__ == "__main__":
    unittest.main()
