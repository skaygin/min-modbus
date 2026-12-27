"""The desktop server, in ASCII framing, given frames that pymodbus cannot send: damaged ones, and requests that
a correct client does not make.

The frames are written here, character by character (harness.py). What is expected comes from
"MODBUS over Serial Line" V1.02, section 2.5.2, and the Application Protocol V1.1b3, as
distilled in docs/reference/20-serial-line.md (section 4, ASCII mode; section 1, addresses and
broadcast) and docs/reference/10-application-protocol.md, and from the header of
src/modbus/ModbusAscii.h where the device decides.

The LRCs in the literal frames were worked out by hand: the two's complement of the sum of the
bytes.
"""

import time
import unittest

import harness
from harness import exception, frame

# Reads holding register 0x0200. 01 + 03 + 02 + 00 + 00 + 01 = 0x07, LRC = 0xF9.
READ = ":010302000001F9\r\n"
# Writes 0x0000 to holding register 0x0200. 01 + 06 + 02 = 0x09, LRC = 0xF7.
CLEAR = ":010602000000F7\r\n"
# The answer to READ when the register is 0. 01 + 03 + 02 = 0x06, LRC = 0xFA.
READ_ZERO = ":0103020000FA\r\n"


def tearDownModule():
    harness.stop_server()


@unittest.skipIf(harness.SERIAL_PORT, "needs the desktop server")
class FrameTests(unittest.TestCase):
    def setUp(self):
        self.line = harness.RawLine()
        self.assertEqual(CLEAR, self.line.ask(CLEAR))

    def tearDown(self):
        self.line.close()

    def dropped(self, text):
        """Nothing comes back, and the next good request is answered."""
        self.assertTrue(self.line.silent(text), text)
        self.assertEqual(READ_ZERO, self.line.ask(READ))

    # ---- frames ----------------------------------------------------------------------------

    def test_request_and_answer(self):
        self.assertEqual(READ_ZERO, self.line.ask(READ))
        # a write of one register is answered with the request itself
        # 01 + 06 + 02 + 00 + 12 + 34 = 0x4F, LRC = 0xB1
        self.assertEqual(":010602001234B1\r\n", self.line.ask(":010602001234B1\r\n"))
        # 01 + 03 + 02 + 12 + 34 = 0x4C, LRC = 0xB4
        self.assertEqual(":0103021234B4\r\n", self.line.ask(READ))

    def test_lower_case_digits(self):
        # accepted; the answer has upper-case digits (ModbusAscii.h)
        # 01 + 06 + 02 + 00 + AB + CD = 0x181, LRC = 0x7F
        self.assertEqual(":01060200ABCD7F\r\n", self.line.ask(":01060200abcd7f\r\n"))
        # 01 + 03 + 02 + AB + CD = 0x17E, LRC = 0x82
        self.assertEqual(":010302ABCD82\r\n", self.line.ask(":010302000001f9\r\n"))

    def test_exception_answer(self):
        # no register at 0x5555: 01 + 83 + 02 = 0x86, LRC = 0x7A
        self.assertEqual(":0183027A\r\n", self.line.ask(frame(1, [0x03, 0x55, 0x55, 0x00, 0x01])))
        # function code 0x41 does not exist here: 01 + C1 + 01 = 0xC3, LRC = 0x3D
        self.assertEqual(":01C1013D\r\n", self.line.ask(frame(1, [0x41])))

    def test_wrong_lrc(self):
        self.dropped(":010302000001F8\r\n")
        self.dropped(":010302000001FA\r\n")
        self.dropped(":01030200000100\r\n")
        # a changed data byte under the old LRC
        self.dropped(":010302000002F9\r\n")

    def test_damaged_frames(self):
        self.dropped("010302000001F9\r\n")  # no colon
        self.dropped(":010302000001F\r\n")  # half a byte
        self.dropped(":01030200000GF9\r\n")  # not a hex digit
        self.dropped(":0103 02000001F9\r\n")  # a space
        self.dropped(":010302000001F9\n")  # no carriage return
        self.dropped(":010302000001F9\rX")  # no line feed
        self.dropped(":\r\n")  # nothing
        self.dropped(":01FF\r\n")  # an address and an LRC, no function code

    def test_colon_starts_a_new_frame(self):
        # an unfinished frame is given up when the next colon comes
        self.assertEqual(READ_ZERO, self.line.ask(":01030200" + READ))
        self.assertEqual(READ_ZERO, self.line.ask(":0106020012" + READ))
        self.assertEqual(READ_ZERO, self.line.ask(":::" + READ))

    def test_text_between_frames(self):
        self.assertEqual(READ_ZERO, self.line.ask("\r\nnoise 0123\r\n" + READ))

    def test_frame_in_pieces(self):
        for character in READ[:-1]:
            self.line.send(character)
            time.sleep(0.005)
        self.assertEqual(b"", self.line.read_frame(self.line.SILENCE))
        self.assertEqual(READ_ZERO, self.line.ask(READ[-1]))

    def test_two_frames_at_once(self):
        self.line.send(":010602000001F6\r\n" + READ)  # 01 + 06 + 02 + 01 = 0x0A
        self.assertEqual(b":010602000001F6\r\n", self.line.read_frame())
        self.assertEqual(b":0103020001F9\r\n", self.line.read_frame())  # 01 + 03 + 02 + 01 = 0x07

    def test_frame_too_long(self):
        # 256 bytes between colon and CR do not fit a buffer of 255: dropped, though the LRC
        # is right (ModbusAscii.h)
        body = bytes([1, 0x10, 0x40, 0x00, 0x00, 0x7C, 0xF8]) + bytes(248)
        self.assertEqual(256, len(body) + 1)
        self.dropped(frame(body[0], body[1:]))
        # the longest that fits is answered: 123 registers
        body = bytes([0x10, 0x40, 0x00, 0x00, 0x7B, 0xF6]) + bytes(246)
        self.assertEqual(bytes([0x10, 0x40, 0x00, 0x00, 0x7B]), self.line.request(body))

    # ---- addresses (20-serial-line.md, section 1) ---------------------------------------------

    def test_other_addresses(self):
        for unit in (2, 0x11, 247, 248, 255):
            self.dropped(frame(unit, [0x03, 0x02, 0x00, 0x00, 0x01]))

    def test_broadcast(self):
        # writes are carried out and not answered
        self.dropped(frame(0, [0x06, 0x02, 0x01, 0x11, 0x11]))
        self.dropped(frame(0, [0x10, 0x02, 0x02, 0x00, 0x02, 0x04, 0x22, 0x22, 0x33, 0x33]))
        self.dropped(frame(0, [0x05, 0x00, 0x00, 0xFF, 0x00]))
        self.dropped(frame(0, [0x0F, 0x00, 0x01, 0x00, 0x03, 0x01, 0x05]))
        self.assertEqual(
            bytes([0x03, 0x06, 0x11, 0x11, 0x22, 0x22, 0x33, 0x33]),
            self.line.request([0x03, 0x02, 0x01, 0x00, 0x03]),
        )
        self.assertEqual(bytes([0x01, 0x01, 0x0B]), self.line.request([0x01, 0x00, 0x00, 0x00, 0x04]))
        # a broadcast that would only be refused is not answered either
        self.dropped(frame(0, [0x06, 0x55, 0x55, 0x00, 0x01]))
        # reads are not for broadcast
        self.dropped(frame(0, [0x03, 0x02, 0x00, 0x00, 0x01]))
        self.dropped(frame(0, [0x01, 0x00, 0x00, 0x00, 0x01]))

    # ---- requests a correct client does not send (10-application-protocol.md) -----------------

    def test_read_quantities(self):
        # registers: 1 to 125 (FC 03, FC 04)
        for function in (0x03, 0x04):
            self.assertEqual(exception(function, 3), self.line.request([function, 0x40, 0x00, 0x00, 0x00]))
            self.assertEqual(exception(function, 3), self.line.request([function, 0x40, 0x00, 0x00, 0x7E]))
            self.assertEqual(250, self.line.request([function, 0x40, 0x00, 0x00, 0x7D])[1])
        # bits: 1 to 2000 (FC 01, FC 02)
        for function in (0x01, 0x02):
            self.assertEqual(exception(function, 3), self.line.request([function, 0x10, 0x00, 0x00, 0x00]))
            self.assertEqual(exception(function, 3), self.line.request([function, 0x10, 0x00, 0x07, 0xD1]))
            self.assertEqual(250, self.line.request([function, 0x10, 0x00, 0x07, 0xD0])[1])

    def test_write_single_coil_values(self):
        # only 0x0000 and 0xFF00 (FC 05)
        self.assertEqual(bytes([0x05, 0x00, 0x00, 0x00, 0x00]), self.line.request([0x05, 0x00, 0x00, 0x00, 0x00]))
        for value in ([0x00, 0x01], [0xFF, 0xFF], [0x00, 0xFF], [0x12, 0x34]):
            self.assertEqual(exception(0x05, 3), self.line.request([0x05, 0x00, 0x00] + value))
        self.assertEqual(bytes([0x01, 0x01, 0x00]), self.line.request([0x01, 0x00, 0x00, 0x00, 0x01]))

    def test_write_multiple_quantities(self):
        # FC 16: 1 to 123 registers, byte count = 2 x quantity
        self.assertEqual(exception(0x10, 3), self.line.request([0x10, 0x02, 0x00, 0x00, 0x00, 0x00]))
        self.assertEqual(exception(0x10, 3), self.line.request([0x10, 0x02, 0x00, 0x00, 0x02, 0x02, 0x00, 0x01]))
        self.assertEqual(
            exception(0x10, 3), self.line.request([0x10, 0x02, 0x00, 0x00, 0x01, 0x04, 0x00, 0x01, 0x00, 0x02])
        )
        # FC 15: 1 to 1968 coils, byte count = the bytes that hold them
        self.assertEqual(exception(0x0F, 3), self.line.request([0x0F, 0x00, 0x00, 0x00, 0x00, 0x00]))
        self.assertEqual(exception(0x0F, 3), self.line.request([0x0F, 0x00, 0x00, 0x00, 0x09, 0x01, 0xFF]))
        self.assertEqual(
            exception(0x0F, 3), self.line.request(bytes([0x0F, 0x10, 0x00, 0x07, 0xB1, 0xF7]) + bytes(247))
        )
        # none of them wrote anything
        self.assertEqual(READ_ZERO, self.line.ask(READ))

    def test_wrong_length(self):
        # a request with too few or too many bytes for its function code: exception 03
        self.assertEqual(exception(0x03, 3), self.line.request([0x03]))
        self.assertEqual(exception(0x03, 3), self.line.request([0x03, 0x02, 0x00, 0x00]))
        self.assertEqual(exception(0x03, 3), self.line.request([0x03, 0x02, 0x00, 0x00, 0x01, 0x00]))
        self.assertEqual(exception(0x06, 3), self.line.request([0x06, 0x02, 0x00, 0x00]))

    def test_address_past_the_end(self):
        # the last address is 0xFFFF; a block that would pass it is not there
        self.assertEqual(exception(0x03, 2), self.line.request([0x03, 0xFF, 0xFF, 0x00, 0x02]))
        self.assertEqual(exception(0x01, 2), self.line.request([0x01, 0xFF, 0xFF, 0x00, 0x02]))


if __name__ == "__main__":
    unittest.main()
