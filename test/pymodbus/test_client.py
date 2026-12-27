"""The desktop server driven by pymodbus, a Modbus client that is not our own code.

Over a TCP socket, in ASCII and in RTU framing: the same tests for both. With MINMODBUS_PORT
set (harness.py) they run once, over that serial port, against a board. What is expected comes from the Modbus Application
Protocol V1.1b3 as distilled in docs/reference/10-application-protocol.md (the sections named
below are that file's), and from the header comments of the library for what the specification
leaves to the device. The device is described in test/server/main.cpp.
"""

import logging
import time
import unittest

from pymodbus import FramerType
from pymodbus.client import ModbusSerialClient, ModbusTcpClient
from pymodbus.exceptions import ModbusIOException

import harness

logging.getLogger("pymodbus").setLevel(logging.CRITICAL)

ILLEGAL_FUNCTION = 1
ILLEGAL_DATA_ADDRESS = 2
ILLEGAL_DATA_VALUE = 3


def tearDownModule():
    harness.stop_server()


class ClientCases:
    """The tests; the classes at the end of the file say over what they run."""

    FRAMING = "ascii"

    @classmethod
    def setUpClass(cls):
        framer = FramerType.RTU if cls.FRAMING == "rtu" else FramerType.ASCII
        if harness.SERIAL_PORT:
            cls.client = ModbusSerialClient(
                harness.SERIAL_PORT,
                framer=framer,
                baudrate=harness.SERIAL_BAUD,
                bytesize=8 if cls.FRAMING == "rtu" else 7,
                parity="E",
                stopbits=1,
                timeout=1,
                retries=0,
            )
        else:
            cls.client = ModbusTcpClient(
                harness.HOST, port=harness.start_server(cls.FRAMING), framer=framer, timeout=1, retries=0
            )
        if not cls.client.connect():
            raise AssertionError("pymodbus could not connect")
        if harness.SERIAL_PORT:
            time.sleep(2.5)  # opening the port resets an Arduino; its bootloader takes a while

    @classmethod
    def tearDownClass(cls):
        cls.client.close()

    # ---- helpers -------------------------------------------------------------------------

    def ok(self, response):
        self.assertFalse(response.isError(), response)
        return response

    def refused(self, response, code):
        self.assertTrue(response.isError(), response)
        self.assertEqual(code, response.exception_code)

    def holding(self, address, count=1):
        return list(self.ok(self.client.read_holding_registers(address, count=count)).registers)

    def coils(self, address, count=1):
        return list(self.ok(self.client.read_coils(address, count=count)).bits[:count])

    # ---- registers -----------------------------------------------------------------------

    def test_write_and_read_holding_registers(self):
        # function codes 16 and 03 (sections FC 16, FC 03)
        self.ok(self.client.write_registers(0x0200, [0x0001, 0xABCD, 0xFFFF, 0x8000]))
        self.assertEqual([0x0001, 0xABCD, 0xFFFF, 0x8000], self.holding(0x0200, 4))
        # a read may begin inside an entry
        self.assertEqual([0xABCD, 0xFFFF], self.holding(0x0201, 2))
        # function code 06 (section FC 06)
        self.ok(self.client.write_register(0x0202, 0x1234))
        self.assertEqual([0x0001, 0xABCD, 0x1234, 0x8000], self.holding(0x0200, 4))

    def test_read_input_registers(self):
        # function code 04 (section FC 04): constants in flash
        response = self.ok(self.client.read_input_registers(0x0000, count=3))
        self.assertEqual([0x1234, 0x0001, 0x0100], list(response.registers))
        # the input registers at 0x0100 are the variables of holding 0x0200
        self.ok(self.client.write_registers(0x0200, [11, 22, 33, 44]))
        response = self.ok(self.client.read_input_registers(0x0100, count=4))
        self.assertEqual([11, 22, 33, 44], list(response.registers))
        # the input registers cannot be reached with the holding registers' function code
        self.refused(self.client.read_holding_registers(0x0000, count=3), ILLEGAL_DATA_ADDRESS)

    def test_32_bit_variable_high_word_first(self):
        self.ok(self.client.write_registers(0x0300, [0x1234, 0x5678]))
        self.assertEqual([0x1234, 0x5678], self.holding(0x0300, 2))
        # the same variable without the exchange: the desktop is little endian, as AVR and ESP32
        self.assertEqual([0x5678, 0x1234], self.holding(0x0310, 2))
        # one half alone
        self.ok(self.client.write_register(0x0301, 0x9ABC))
        self.assertEqual([0x1234, 0x9ABC], self.holding(0x0300, 2))

    def test_byte_registers(self):
        self.ok(self.client.write_registers(0x1000, [0, 1, 254, 255]))
        self.assertEqual([0, 1, 254, 255], self.holding(0x1000, 4))
        # a value above 255 is refused with exception 03 (ModbusMap.h)
        self.refused(self.client.write_register(0x1000, 256), ILLEGAL_DATA_VALUE)
        self.assertEqual([0], self.holding(0x1000))

    @unittest.skipIf(harness.SERIAL_PORT, "not on a board: it would change the board's EEPROM")
    def test_eeprom_registers(self):
        self.ok(self.client.write_registers(0x0900, [0x12, 0xFF, 0x00, 0x34]))
        self.assertEqual([0x12, 0xFF, 0x00, 0x34], self.holding(0x0900, 4))
        self.refused(self.client.write_register(0x0901, 0x0100), ILLEGAL_DATA_VALUE)
        self.ok(self.client.write_registers(0x9000, [0xBEEF, 0x0001, 0xFF00, 0x00FF]))
        self.assertEqual([0xBEEF, 0x0001, 0xFF00, 0x00FF], self.holding(0x9000, 4))
        # the two EEPROM blocks do not touch each other
        self.assertEqual([0x12, 0xFF, 0x00, 0x34], self.holding(0x0900, 4))

    def test_function_entry(self):
        self.ok(self.client.write_register(0xA000, 1000))
        self.assertEqual([1000], self.holding(0xA000))
        # the handler refuses a value
        self.refused(self.client.write_register(0xA000, 1001), ILLEGAL_DATA_VALUE)
        self.assertEqual([1000], self.holding(0xA000))
        # the second register is the uptime: read with the first, and not written
        first, uptime = self.holding(0xA000, 2)
        self.assertEqual(1000, first)
        self.assertLess(uptime, 60)
        self.refused(self.client.write_register(0xA001, 5), ILLEGAL_DATA_ADDRESS)

    # ---- bits ----------------------------------------------------------------------------

    def test_write_and_read_coils(self):
        # function code 15 (section FC 15), 01 (FC 01) and 02 (FC 02)
        pattern = [True, False, True, True, False, False, True, False]
        self.ok(self.client.write_coils(0x0000, pattern))
        self.assertEqual(pattern, self.coils(0x0000, 8))
        self.assertEqual(pattern[2:5], self.coils(0x0002, 3))
        response = self.ok(self.client.read_discrete_inputs(0x0000, count=8))
        self.assertEqual(pattern, list(response.bits[:8]))
        # function code 05 (section FC 05)
        self.ok(self.client.write_coil(0x0001, True))
        self.ok(self.client.write_coil(0x0000, False))
        self.assertEqual([False, True] + pattern[2:], self.coils(0x0000, 8))

    def test_coils_across_bytes_and_entries(self):
        # 20 coils that begin in the middle of a byte and cross from one entry into the next
        # (the entries are 248 bits long)
        start = 0x1000 + 248 - 7
        pattern = [bool((0xA5C3F >> i) & 1) for i in range(20)]
        self.ok(self.client.write_coils(start - 3, [False] * 26))
        self.ok(self.client.write_coils(start, pattern))
        self.assertEqual([False] * 3 + pattern + [False] * 3, self.coils(start - 3, 26))
        response = self.ok(self.client.read_discrete_inputs(start, count=20))
        self.assertEqual(pattern, list(response.bits[:20]))

    def test_function_coil(self):
        self.ok(self.client.write_coil(0x5000, True))
        self.assertEqual([True], self.coils(0x5000))
        self.ok(self.client.write_coil(0x5000, False))
        self.assertEqual([False], self.coils(0x5000))

    # ---- the longest requests --------------------------------------------------------------

    def test_longest_register_requests(self):
        # 123 registers written (FC 16), 125 read (FC 03, FC 04): the largest of the specification
        values = [(i * 257 + 1) & 0xFFFF for i in range(125)]
        self.ok(self.client.write_registers(0x4000, values[:123]))
        self.ok(self.client.write_registers(0x4000 + 123, values[123:]))
        self.assertEqual(values, self.holding(0x4000, 125))
        response = self.ok(self.client.read_input_registers(0x4000, count=125))
        self.assertEqual(values, list(response.registers))

    def test_longest_bit_requests(self):
        # 1968 coils written (FC 15), 2000 read (FC 01, FC 02)
        pattern = [(i * 7 + i // 13) % 3 == 0 for i in range(2000)]
        self.ok(self.client.write_coils(0x1000, pattern[:1968]))
        self.ok(self.client.write_coils(0x1000 + 1968, pattern[1968:]))
        self.assertEqual(pattern, self.coils(0x1000, 2000))
        response = self.ok(self.client.read_discrete_inputs(0x1000, count=2000))
        self.assertEqual(pattern, list(response.bits[:2000]))

    # ---- exceptions (section 4) ------------------------------------------------------------

    def test_illegal_function(self):
        # function codes that are not built: 07 and 22
        self.refused(self.client.read_exception_status(), ILLEGAL_FUNCTION)
        self.refused(self.client.mask_write_register(address=0x0200), ILLEGAL_FUNCTION)

    def test_illegal_data_address(self):
        self.refused(self.client.read_holding_registers(0x5555, count=1), ILLEGAL_DATA_ADDRESS)
        # one register past the end of an entry
        self.refused(self.client.read_holding_registers(0x0200, count=9), ILLEGAL_DATA_ADDRESS)
        self.refused(self.client.read_input_registers(0x0000, count=4), ILLEGAL_DATA_ADDRESS)
        self.refused(self.client.read_coils(0x0000, count=9), ILLEGAL_DATA_ADDRESS)
        self.refused(self.client.read_discrete_inputs(0x5000, count=1), ILLEGAL_DATA_ADDRESS)
        self.refused(self.client.write_register(0x0208, 1), ILLEGAL_DATA_ADDRESS)
        self.refused(self.client.write_coil(0x0008, True), ILLEGAL_DATA_ADDRESS)

    def test_write_is_checked_as_a_whole(self):
        # the third register does not exist: nothing is written (ModbusRequest.h)
        self.ok(self.client.write_registers(0x0206, [1, 2]))
        self.refused(self.client.write_registers(0x0206, [7, 8, 9]), ILLEGAL_DATA_ADDRESS)
        self.assertEqual([1, 2], self.holding(0x0206, 2))
        self.ok(self.client.write_coils(0x0000, [False] * 8))
        self.refused(self.client.write_coils(0x0004, [True] * 5), ILLEGAL_DATA_ADDRESS)
        self.assertEqual([False] * 8, self.coils(0x0000, 8))

    def test_handler_refuses_while_writing(self):
        # a handler is not asked when the request is checked; when it refuses, the items
        # before it are written (ModbusRequest.h)
        self.ok(self.client.write_registers(0x1000, [0, 0, 0, 0]))
        self.refused(self.client.write_registers(0x1000, [1, 2, 300, 4]), ILLEGAL_DATA_VALUE)
        self.assertEqual([1, 2, 0, 0], self.holding(0x1000, 4))
        self.ok(self.client.write_register(0xA000, 0))
        self.refused(self.client.write_registers(0xA000, [500, 1]), ILLEGAL_DATA_ADDRESS)
        self.assertEqual([500], self.holding(0xA000))

    # ---- addressing ------------------------------------------------------------------------

    def test_another_unit_is_not_answered(self):
        with self.assertRaises(ModbusIOException):
            self.client.read_holding_registers(0x0200, count=1, device_id=2)
        self.holding(0x0200)

    def test_broadcast_write(self):
        # unit address 0: carried out, not answered
        self.ok(self.client.write_register(0x0205, 1))
        self.assertIsNone(self.client.write_register(0x0205, 0x7777, device_id=0, no_response_expected=True))
        # the client leaves the line silent after a broadcast (the turnaround delay of the
        # specification); in RTU the next request would otherwise run into this one
        time.sleep(0.2)
        self.assertEqual([0x7777], self.holding(0x0205))


@unittest.skipIf(harness.SERIAL_PORT and harness.SERIAL_FRAMING != "ascii", "the board speaks RTU")
class AsciiClientTests(ClientCases, unittest.TestCase):
    FRAMING = "ascii"


@unittest.skipIf(harness.SERIAL_PORT and harness.SERIAL_FRAMING != "rtu", "the board speaks ASCII")
class RtuClientTests(ClientCases, unittest.TestCase):
    FRAMING = "rtu"


if __name__ == "__main__":
    unittest.main()
