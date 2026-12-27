# MODBUS Application Protocol Specification V1.1a - implementer's reference

These are our notes on the MODBUS Application Protocol Specification, published by the Modbus Organization (modbus.org). It belongs to its publisher and is not included in this repository. Short passages are quoted and marked as quotations; everything else is in our own words.

Source: `.work/standards/text/Modbus_Application_Protocol_V1_1a.txt` (Modbus-IDA, June 4, 2004, 51 pages, plain text converted from PDF). Read in full.

Conventions in this file:
- "§x.y" is the section number of the source. Facts are extracted from the source only. Where the PDF-to-text conversion garbled a table or figure, that is said explicitly (see also section 8).
- Part 7 ("Implementation notes for MinModbus") is the only part that is the author's own analysis, and is labelled as such. Derived arithmetic elsewhere is marked "(derived)".
- The spec says "client/server" and "master/slave" interchangeably (§1.1, §6.8). This file uses client/server.
- All multi-byte quantities are big-endian (§4.2). `0x` numbers are hex.

---

## 1. Overview

### 1.1 PDU and ADU (§4.1)
- The spec defines a PDU "independent of the underlying communication layers". Mapping onto a bus or network "can introduce some additional fields on the application data unit (ADU)" (§4.1).
- ADU (Fig. 3) = additional address + function code + data + error check; the PDU is function code + data.
- Three PDUs are defined (§4.1):
  - `mb_req_pdu = {function_code [1 byte], request_data [n bytes]}`
  - `mb_rsp_pdu = {function_code [1 byte], response_data [n bytes]}`
  - `mb_excep_rsp_pdu = {exception-function_code [1 byte] = function code + 0x80, exception_code [1 byte]}` (the text prints the second field as `request_data` in the formula, an evident typo; the field list below it says `exception_code`).
- The ADU is built by the client that initiates a transaction (§4.1).
- A request with no data field is legal: "The data field may be nonexistent (of zero length) in certain kinds of requests... The function code alone specifies the action" (§4.1). (Used by FC 07, 11, 12, 17.)
- Function code 0 is not valid (§4.1).

### 1.2 Maximum sizes (§4.1)
| Item | Size | Where it comes from |
|---|---|---|
| Serial-line ADU | 256 bytes | "size constraint inherited from the first MODBUS implementation on Serial Line network (max. RS485 ADU = 256 bytes)" |
| PDU | **253 bytes** | 256 - server address (1) - CRC (2) |
| RS232/RS485 ADU | 256 bytes | 253 + address (1) + CRC (2) |
| TCP ADU | **260 bytes** | 253 + MBAP header (7 bytes) |

The spec does not describe the MBAP header, RTU CRC/framing or ASCII LRC/framing; those are in other documents (§1.1 refers to "MODBUS Messaging Implementation Guide V1.0a" for TCP). ASCII message end delimiter is mentioned only in FC 08/03 (default LF; §6.8.1).

### 1.3 Data encoding (§4.2)
- Addresses and data items are big-endian: for a quantity larger than one byte the most significant byte is sent first. Example: register 0x1234 is sent as 0x12 then 0x34 (§4.2).
- Register contents: "binary contents right justified within each byte; first byte contains the high order bits" (§6.3, §6.4).
- Bit packing for coils/inputs: LSB of the first data byte is the first addressed item; following items go toward the MSB, then LSB to MSB of subsequent bytes; unused high bits of the final byte are zero-filled (§6.1, §6.2; for FC 15 "Unused bits in the last data byte should be zero-filled", §6.11).

### 1.4 Data model (§4.3, §4.4)
| Primary table | Object type | Access | 
|---|---|---|
| Discrete Inputs | single bit | read-only |
| Coils | single bit | read-write |
| Input Registers | 16-bit word | read-only |
| Holding Registers | 16-bit word | read-write |

- Each table allows individual selection of 65536 items (§4.3).
- The tables may overlay each other in the device ("perfectly acceptable, and very common"); read/write and bit/word distinctions "do not imply any application behavior" (§4.3).
- Operations span multiple consecutive items "up to a data size limit which is dependent on the transaction function code" (§4.3).
- Addressing (§4.4): in the PDU each datum is addressed **0 to 65535**. In the data model each element in a block is numbered **1 to n**. "A MODBUS data numbered X is addressed in the MODBUS PDU X-1". The mapping between the data model and the device application is "totally vendor device specific".

### 1.5 Function code categories (§5, Fig. 10)
- Valid function codes: 1 to 255 decimal; "128 - 255 reserved for exception responses" (§4.1). 0 invalid.
- **Public** codes: well defined, unique, validated by the community, documented, with conformance test; includes assigned codes and unassigned codes reserved for future use (§5).
- **User-defined**: two ranges, **65 to 72** and **100 to 110** decimal. No uniqueness guarantee (§5).
- **Reserved**: codes used by some companies for legacy products, not available for public use (§5). Annex A lists them: FC `9, 10, 13, 14, 41, 42, 90, 91, 125, 126, 127` entirely; FC `8` sub-functions `19` and `21-65535`; FC `43` MEI types `0-12` and `15-255` (Annex A, §6.19). (Fig. 10 shows public ranges 1-64, 73-99, 111-127; the figure text is sparse and I read the ranges from the 65/72/100/110 boundaries and the "127" top label.)

### 1.6 Exception response form (§4.1, §4.5, §7)
- Normal response: function code echoed unchanged (§4.1).
- Exception response: function code = request function code + 0x80 (MSB set), followed by one exception code byte (§4.1, §7). "All function codes have a MSB of 0 (their values are all below 80 hexadecimal)" (§7).
- Exception example (§7): request `01 04 A1 00 01`... as printed: function 01, start address 04A1, quantity 0001 -> response `81 02`.
- FC 43 is documented with an extra MEI-type byte in its exception PDU (`AB 0E <code>`); see §3 FC 43 and section 8.

---

## 2. Function code summary table

Request/response sizes below are PDU bytes including the function code byte. "Q" = quantity. "Derived" sizes are my arithmetic from the field layouts. Section refs in the first column.

| FC (hex) | Sub | Name | Table | Request PDU | Normal response PDU | Quantity / limit (as stated) | Exceptions listed |
|---|---|---|---|---|---|---|---|
| 01 (0x01) §6.1 | - | Read Coils | Coils | 5 | 2 + ceil(Q/8) | Q = 1..2000 (0x07D0) | 01,02,03,04 |
| 02 (0x02) §6.2 | - | Read Discrete Inputs | Discrete Inputs | 5 | 2 + ceil(Q/8) | Q = 1..2000 (0x07D0) | 01,02,03,04 |
| 03 (0x03) §6.3 | - | Read Holding Registers | Holding Regs | 5 | 2 + 2Q | Q = 1..125 (0x7D) | 01,02,03,04 |
| 04 (0x04) §6.4 | - | Read Input Registers | Input Regs | 5 | 2 + 2Q | Q = 1..125 (0x7D); text says "1 to approx. 125" | 01,02,03,04 |
| 05 (0x05) §6.5 | - | Write Single Coil | Coils | 5 | 5 (echo) | value 0x0000 or 0xFF00 | 01,02,03,04 |
| 06 (0x06) §6.6 | - | Write Single Register | Holding Regs | 5 | 5 (echo) | value 0x0000..0xFFFF | 01,02,03,04 |
| 07 (0x07) §6.7 | - | Read Exception Status (serial only) | device-specific (8 bits) | 1 | 2 | - | 01,04 |
| 08 (0x08) §6.8 | 00-04,0A-12,14 | Diagnostics (serial only) | - | 3 + 2N | 3 + 2N | see §3 FC 08 | 01,03,04 |
| 11 (0x0B) §6.9 | - | Get Comm Event Counter (serial only) | - | 1 | 5 | - | 01,04 |
| 12 (0x0C) §6.10 | - | Get Comm Event Log (serial only) | - | 1 | 2 + (6 + events), events 0..64 | events 0..64 | 01,04 |
| 15 (0x0F) §6.11 | - | Write Multiple Coils | Coils | 6 + ceil(Q/8) | 5 | Q = 1..1968 (0x07B0) | 01,02,03,04 |
| 16 (0x10) §6.12 | - | Write Multiple Registers | Holding Regs | 6 + 2Q | 5 | Q = 1..0x78 (120) in request table; see ambiguity in section 8 | 01,02,03,04 |
| 17 (0x11) §6.13 | - | Report Slave ID (serial only) | - | 1 | 2 + byte count (device specific) | - | 01,04 |
| 20 (0x14) §6.14 | ref type 06 | Read File Record | Files (records) | 2 + 7k, byte count 0x07..0xF5 | 2 + resp data length (0x07..0xF5) | file has 10000 records (0..9999) | 01,02,03,04,08 (see §3) |
| 21 (0x15) §6.15 | ref type 06 | Write File Record | Files | 2 + request data length (0x07..0xF5) | echo of request | 10000 records per file | 01,02,03,04,08 |
| 22 (0x16) §6.16 | - | Mask Write Register | Holding Regs | 7 | 7 (echo) | - | 01,02,03,04 |
| 23 (0x17) §6.17 | - | Read/Write Multiple Registers | Holding Regs | 10 + 2W | 2 + 2R | R, W: text "1 to approx. 0x76"; diagram R 1..0x7D, W 1..0x79 | 01,02,03,04 |
| 24 (0x18) §6.18 | - | Read FIFO Queue | Holding-reg FIFO | 3 | 5 + 2N, N <= 31 | FIFO count <= 31 | 01,02,03,04 |
| 43 (0x2B) §6.19 | MEI 13 (0x0D) §6.20 | CANopen General Reference | - | not specified here | not specified here | "256 byte limitation" | not specified here |
| 43 (0x2B) §6.21 | MEI 14 (0x0E) | Read Device Identification | - | 4 | 7 + objects | codes 01-04 | 01,02,03,04 |

Notes on the table:
- "Serial Line only" is stated in the section titles of FC 07, 08, 11, 12, 17 (contents list, §6.7-§6.13). All other codes are not so marked.
- The public function code overview table in §5.1 is heavily garbled by the conversion (columns interleaved, e.g. it prints "16 10 6.12" next to Mask Write). Use the section headings (§6.x) as the authoritative code list; they are internally consistent. Code list from headings: 01, 02, 03, 04, 05, 06, 07, 08, 11, 12, 15, 16, 17, 20/6, 21/6, 22, 23, 24, 43, 43/13, 43/14.
- Request/response size columns are derived from the field tables.

---

## 3. Per-function sections

General server model that applies to every FC (§4.5, Fig. 9, and each per-FC state diagram): validation order is
1. function code supported? no -> exception **01**;
2. data value / quantity / byte-count checks? fail -> exception **03**;
3. data address (start, and start+quantity) valid? fail -> exception **02**;
4. execute; failure -> exception **04**;
5. success -> normal response.
The Fig. 9 generic diagram labels: "Validate function code" -> ExceptionCode_1; "Validate data address" invalid -> ExceptionCode_2; "Validate data value" invalid -> ExceptionCode_3; "Execute MB function" failure -> ExceptionCode_4_5_6. (The generic figure's box order reads function, address, value, but the per-FC figures all test value/quantity -> 03 BEFORE address -> 02. The text of the generic figure is positionally garbled. I follow the per-FC figures.) Exception codes 05 and 06 are listed under "execute" in Fig. 9 (§4.5).

All exception responses: `FC|0x80, code`.

### FC 01 (0x01) Read Coils (§6.1)
Request PDU (5 bytes):
| Field | Bytes | Range |
|---|---|---|
| Function code | 1 | 0x01 |
| Starting address | 2 | 0x0000..0xFFFF |
| Quantity of coils | 2 | 1..2000 (0x07D0) |

Normal response:
| Field | Bytes | Value |
|---|---|---|
| Function code | 1 | 0x01 |
| Byte count | 1 | N = Q/8, +1 if remainder != 0 |
| Coil status | N | bit-packed, LSB = first coil (1 = ON, 0 = OFF) |

(The table prints "n = N or N+1" for the data length; the footnote defines N as above, so the data length is exactly N.)
Exception: `0x81` + code 01, 02, 03 or 04.
Server validation (Fig. 11): FC supported? else 01 -> `0x0001 <= Quantity <= 0x07D0`? else 03 -> start address OK AND start+quantity OK? else 02 -> read outputs OK? else 04.
Example (§6.1): read coils 20-38: request `01 00 13 00 13`; response `01 03 CD 6B 05` (coils 27-20 = 0xCD, 35-28 = 0x6B, 38-36 = 0x05). The printed response bytes are scrambled in the text but the narrative confirms CD and 05; 6B is the middle byte per the table order.
Client notes: byte count must equal ceil(Q/8) of the issued request; PDU length must be 2 + byte count; unused high bits of the last byte are zero (text says "will be padded with zeros").

### FC 02 (0x02) Read Discrete Inputs (§6.2)
Identical in layout to FC 01 with function code 0x02, "Quantity of inputs" 1..2000 (0x07D0), exception function code 0x82, exception codes 01/02/03/04. Validation order as Fig. 12 (same as FC 01).
Example: inputs 197-218 (22 inputs): request `02 00 C4 00 16`; response `02 03 AC DB 35`. (Narrative confirms AC and 35; DB is the middle byte.)
Client notes: as FC 01.

### FC 03 (0x03) Read Holding Registers (§6.3)
Request: FC 0x03, starting address 2 bytes (0x0000..0xFFFF), quantity of registers 2 bytes (1..125, 0x007D).
Response: FC 0x03, byte count 1 byte (= 2 x N), register values N x 2 bytes (big-endian per register). (Table in the source is scrambled; sizes taken from the field names and example.)
Exception: 0x83, codes 01/02/03/04.
Validation (Fig. 13): FC supported -> 01; `0x0001 <= Quantity <= 0x007D` -> else 03; start and start+quantity OK -> else 02; read OK -> else 04.
Example: registers 108-110: request `03 00 6B 00 03`; response `03 06 02 2B 00 00 00 64`.
Client notes: byte count == 2 x requested quantity; PDU length == 2 + byte count.

### FC 04 (0x04) Read Input Registers (§6.4)
Same as FC 03 with FC 0x04, quantity 0x0001..0x007D, exception function code 0x84. Text says "1 to approx. 125". Validation as Fig. 14, same order as FC 03.
Example: input register 9: request `04 00 08 00 01`; response `04 02 00 0A`.

### FC 05 (0x05) Write Single Coil (§6.5)
Request (5 bytes): FC 0x05; output address 2 bytes (0x0000..0xFFFF); output value 2 bytes, **0x0000 (OFF) or 0xFF00 (ON)**. "All other values are illegal and will not affect the output/coil" (§6.5).
Normal response: echo of request (same 5 bytes), "returned after the coil state has been written".
Exception: 0x85, codes 01/02/03/04.
Validation (Fig. 15): FC supported -> 01; output value == 0x0000 or 0xFF00 -> else **03**; output address OK -> else **02**; write OK -> else 04.
Example: coil 173 ON: request `05 00 AC FF 00`; response identical.
Client notes: response must be byte-identical to request (address and value). Send only 0x0000 / 0xFF00.

### FC 06 (0x06) Write Single Register (§6.6)
Request (5 bytes): FC 0x06; register address 2 bytes; register value 2 bytes, 0x0000..0xFFFF (the table prints "0x0000 or 0xFFFF", which the figure shows as the range `0x0000 <= value <= 0xFFFF`; see section 8).
Response: echo of request, returned after the register is written.
Exception: 0x86, codes 01/02/03/04.
Validation (Fig. 16): FC supported -> 01; value in 0x0000..0xFFFF -> else 03 (can never fail for 16 bits); address OK -> else 02; write OK -> else 04.
Example: register 2 = 0x0003: request/response `06 00 01 00 03`.
Client notes: response must echo address and value.

### FC 07 (0x07) Read Exception Status (serial line only) (§6.7)
Request: 1 byte (FC 0x07), no data.
Response: FC 0x07, output data 1 byte (0x00..0xFF): eight Exception Status outputs, one bit each, lowest output reference in the LSB; contents are device specific.
Exception: 0x87, codes **01 or 04** only.
Validation (Fig. 17): FC supported -> 01; read OK -> else 04.
Example: response `07 6D` (0110 1101: left to right highest to lowest output).

### FC 08 (0x08) Diagnostics (serial line only) (§6.8)
Request: FC 0x08; sub-function 2 bytes; data N x 2 bytes.
Response: FC 0x08 echoed; sub-function 2 bytes echoed; data N x 2 bytes.
Exception: 0x88, codes **01, 03 or 04**.
Validation (Fig. 18): "Function code supported AND Subfunction code supported" -> else 01; data value OK -> else 03; execute -> else 04. No address check (no 02).
General text: "User logic, like discrete and registers, is not accessed by the diagnostics" (§6.8). Certain sub-functions can reset error counters. Force Listen Only Mode can remove a device from the bus (§6.8).

Sub-function list (§6.8.1). All request data fields are 2 bytes (the table gives `00 00` for those that take no data), except Return Query Data (any N x 2) and the ones with data below.
| Sub (hex) | Dec | Name | Request data | Response data |
|---|---|---|---|---|
| 0x0000 | 0 | Return Query Data | any (N x 2 bytes) | echo of request data; "entire response message should be identical to the request" |
| 0x0001 | 1 | Restart Communications Option | 0x0000 or 0xFF00 | echo. 0xFF00 also clears the Communications Event Log; 0x0000 leaves the log as it was |
| 0x0002 | 2 | Return Diagnostic Register | 0x0000 | 16-bit diagnostic register contents |
| 0x0003 | 3 | Change ASCII Input Delimiter | CHAR (high byte) + 0x00 | echo; CHAR replaces the default LF as end-of-message delimiter for future messages |
| 0x0004 | 4 | Force Listen Only Mode | 0x0000 | **no response returned** |
| 0x0005-0x0009 | 5-9 | RESERVED | | |
| 0x000A | 10 | Clear Counters and Diagnostic Register | 0x0000 | echo. Counters are also cleared at power-up |
| 0x000B | 11 | Return Bus Message Count | 0x0000 | total message count: messages detected on the comm system since last restart / clear / power-up |
| 0x000C | 12 | Return Bus Communication Error Count | 0x0000 | CRC error count |
| 0x000D | 13 | Return Bus Exception Error Count | 0x0000 | count of exception responses returned |
| 0x000E | 14 | Return Slave Message Count | 0x0000 | messages addressed to the device (or broadcast) that it has processed |
| 0x000F | 15 | Return Slave No Response Count | 0x0000 | messages addressed to the device for which it returned no response (neither normal nor exception) |
| 0x0010 | 16 | Return Slave NAK Count | 0x0000 | messages for which it returned a NAK exception |
| 0x0011 | 17 | Return Slave Busy Count | 0x0000 | messages for which it returned Slave Device Busy exception |
| 0x0012 | 18 | Return Bus Character Overrun Count | 0x0000 | messages it could not handle due to character overrun |
| 0x0013 | 19 | RESERVED | | |
| 0x0014 | 20 | Clear Overrun Counter and Flag | 0x0000 | echo; clears the overrun error counter and resets the error flag |
| 0x0015-0xFFFF | 21-65535 | RESERVED | | |

Counters: all "since its last restart, clear counters operation, or power-up". The counter width is not stated explicitly; the response data field is 2 bytes (16 bits) in the tables.
Listen Only Mode (§6.8.1, sub 04 and 01): in this mode "any MODBUS messages addressed to it or broadcast are monitored, but no actions will be taken and no responses will be sent"; the only function processed is FC 08 sub 0001 (Restart Communications Option), and it is "the only one that brings the port out of Listen Only Mode"; if in Listen Only Mode when it receives sub 0001, **no response** is returned; if not, a normal response is returned before the restart executes. The restart "executes its power-up confidence tests. Successful completion... will bring the port online."
Example (§6.8.2): Return Query Data with data A5 37: request `08 00 00 A5 37`, response identical.
Client notes: for sub 0x0004 expect no response (a timeout is the expected outcome); for sub 0x0001 a timeout is expected if the server was in listen-only mode. Echoed sub-function and data must equal the request for 00, 01, 03, 0A, 14.

### FC 11 (0x0B) Get Comm Event Counter (serial line only) (§6.9)
Request: 1 byte. Response: FC 0x0B; status 2 bytes; event count 2 bytes (5 bytes total).
Status word: 0xFFFF if a previously issued program command is still being processed (busy); otherwise 0x0000 (§6.9).
Event counter: incremented once for each successful message completion; not incremented for exception responses, poll commands or fetch-event-counter commands. Reset by FC 08 sub 0001 or sub 000A (§6.9).
Exception: 0x8B, codes 01 or 04. Validation (Fig. 19): FC supported -> 01; execute -> 04.
Example: response `0B FF FF 01 08` (event count 264).

### FC 12 (0x0C) Get Comm Event Log (serial line only) (§6.10)
Request: 1 byte. Response: FC 0x0C; byte count 1 byte; status 2 bytes; event count 2 bytes; message count 2 bytes; events (N-6) bytes, N = number of events + 6 (the 3 x 2-byte fields). Events field is **0-64 bytes**; byte 0 is the most recent event; each new event flushes the oldest.
Status and event count are identical to FC 11. Message count is identical to FC 08 sub 000B (§6.10).
Exception: 0x8C, codes 01 or 04. Validation (Fig. 20): FC supported -> 01; execute -> 04.
Event byte types (§6.10):
- Receive event (bit 7 = 1): stored when a query is received, before processing. Bits: 0 unused; 1 communication error; 2,3 unused; 4 character overrun; 5 currently in listen only mode; 6 broadcast received; 7 = 1.
- Send event (bit 7 = 0, bit 6 = 1): stored when processing a request finishes, whether normal, exception or no response. Bits: 0 read exception sent (exception codes 1-3); 1 slave abort exception sent (code 4); 2 slave busy exception sent (codes 5-6); 3 slave program NAK exception sent (code 7); 4 write timeout error occurred; 5 currently in listen only mode; 6 = 1; 7 = 0.
- Entered Listen Only Mode: stored value `0x04`.
- Initiated Communication Restart: stored value `0x00`. Per the text FC 08/01 also selects "Continue on Error" or "Stop on Error" mode: in Continue mode the byte is appended to the log; in Stop on Error mode the byte is added and "the rest of the log is cleared to zeros". (How that mode is selected is not specified in this document beyond that sentence.)
Example: response `0C 08 00 00 01 08 01 21 20 00` - byte count 8, status 0000, event count 0x0108 (264), message count 0x0121 (289), events 0x20 (most recent: entered listen-only... see ambiguity note, the narrative says 0x20 = "entered Listen Only Mode" while §6.10 defines that event as 0x04) and 0x00 (restart). The values printed in the example are scrambled in the text.

### FC 15 (0x0F) Write Multiple Coils (§6.11)
Request:
| Field | Bytes | Range |
|---|---|---|
| Function code | 1 | 0x0F |
| Starting address | 2 | 0x0000..0xFFFF |
| Quantity of outputs | 2 | 0x0001..0x07B0 (1968) |
| Byte count | 1 | N = Q/8, +1 if remainder |
| Outputs value | N | bit packed; 1 = ON, 0 = OFF |
Response: FC 0x0F; starting address 2 bytes; quantity of outputs 2 bytes (0x0001..0x07B0).
Exception: 0x8F, codes 01/02/03/04.
Validation (Fig. 21): FC supported -> 01; `0x0001 <= Quantity <= 0x07B0` AND `Byte Count == N` -> else **03**; start and start+quantity OK -> else 02; write OK -> else 04.
Example: 10 coils from coil 20 (address 0x13): request `0F 00 13 00 0A 02 CD 01`; response `0F 00 13 00 0A`. Unused bits in the last data byte "should be zero-filled".
Client notes: response must echo start address and quantity, not the data.

### FC 16 (0x10) Write Multiple Registers (§6.12)
Request: FC 0x10; starting address 2 bytes; quantity of registers 2 bytes (table: 0x0001..0x0078); byte count 1 byte (= 2 x N); registers value N x 2 bytes.
Response: FC 0x10; starting address 2; quantity of registers 2 (table: "1 to 123 (0x7B)").
Exception: 0x90, codes 01/02/03/04.
Validation (Fig. 22): FC supported -> 01; `0x0001 <= Quantity <= 0x007B` AND `Byte Count == Quantity x 2` -> else **03**; start and start+quantity OK -> else 02; write OK -> else 04.
Text says "(1 to approx. 120 registers)". The three numbers 120 (0x78, request table), 120 (text) and 123 (0x7B, response table and diagram) disagree; see section 8.
Example: write registers at address 1: values 000A, 0102: request `10 00 01 00 02 04 00 0A 01 02`; response `10 00 01 00 02`.
Client notes: response must echo start address and quantity written.

### FC 17 (0x11) Report Slave ID (serial line only) (§6.13)
Request: 1 byte (FC 0x11). Response: FC 0x11; byte count 1 byte; Slave ID (device specific); Run Indicator Status 1 byte (0x00 = OFF, 0xFF = ON); Additional data (device specific). "The data contents are specific to each type of device." The conversion garbled the table, so the exact sizes of Slave ID and Additional data are not stated.
Exception: 0x91, codes 01 or 04. Validation (Fig. 23): FC supported -> 01; execute -> 04.

### FC 20 (0x14) / ref type 6: Read File Record (§6.14)
- A file contains 10000 records addressed 0..9999 (0x0000..0x270F) (§6.14). Request lengths are in bytes, record lengths in registers.
- Each sub-request is 7 bytes: reference type 1 byte (must be 6), file number 2 bytes, starting record number 2 bytes, record length 2 bytes (in registers). Groups may be non-contiguous; references within a group are sequential.
- "Quantity of registers... combined with all other fields in the expected response, must not exceed the allowable length of the MODBUS PDU: 253 bytes."
Request: FC 0x14; byte count 1 byte, **0x07 to 0xF5**; sub-requests (7 bytes each): ref type (06), file number (0x0000..0xFFFF), record number (0x0000..0x270F), register length (N).
Response: FC 0x14; response data length 1 byte (0x07..0xF5 as printed); then for each sub-request a sub-response: file response length 1 byte (0x07..0xF5 as printed), reference type 1 byte (6), record data N x 2 bytes. The "byte count field is the total combined count of bytes in all sub-responses", each sub-response has its own byte count (§6.14). From the example, the sub-response length includes the reference-type byte: length = 1 + 2 x registers.
Exception: 0x94, codes 01, 02, 03, 04 and 08 (the source prints "01 or 02 or 03 or 04 or 08", partly scrambled).
Validation (Fig. 24): FC supported -> 01; `0x07 <= Byte Count <= 0xF5` -> else 03; then "for each sub-req": reference type OK AND file number OK AND record number OK AND starting address + register length OK -> else 02 (the figure labels are positionally ambiguous: exception 03 is drawn next to the byte count test and exception 02 next to the per-sub-request test); read OK -> else 04.
Example (§6.14): group 1 file 4 record 1 length 2; group 2 file 3 record 9 length 2: request `14 0E 06 00 04 00 01 00 02 06 00 03 00 09 00 02`; response `14 0C 05 06 0D FE 00 20 05 06 33 CD 00 40`. (The printed example is column-scrambled; I rebuilt it from the field order.)
Client notes: validate that each sub-response's length byte equals 1 + 2 x requested register length, that the reference type byte is 6, and that the total response data length equals the sum (length byte + 1) of all sub-responses. Max sub-requests in one request = floor(245/7) = 35 (derived).

### FC 21 (0x15) / ref type 6: Write File Record (§6.15)
- Record numbering as FC 20. Each sub-request is 7 bytes plus data: ref type (6), file number (2), starting record (2), record length in registers (2), data 2 bytes per register.
- "The quantity of registers to be written, combined with all other fields in the request, must not exceed the allowable length of the MODBUS PDU: 253 bytes."
Request: FC 0x15; request data length 1 byte (0x07..0xF5); sub-requests: ref type 06; file number (0x0000..0xFFFF); record number (0x0000..0x270F); record length N; record data N x 2 bytes.
Normal response: **echo of the request** (§6.15).
Exception: 0x95, codes 01, 02, 03, 04 and 08.
Validation (Fig. 25): same as FC 20 (byte count 0x07..0xF5 -> 03; per sub-request type/file/record/range -> 02; write -> 04).
Example: file 4, record 7, 3 registers (06AF 04BE 100D): request `15 0D 06 00 04 00 07 00 03 06 AF 04 BE 10 0D`; response identical.
Client notes: response must equal the request byte for byte.
(File record access is for the "extended file area"; exception 08 is "Specialized use in conjunction with function codes 20 and 21 and reference type 6, to indicate that the extended file area failed to pass a consistency check" - see section 4.)

### FC 22 (0x16) Mask Write Register (§6.16)
Request (7 bytes): FC 0x16; reference address 2; AND mask 2; OR mask 2.
Algorithm (§6.16): `Result = (Current Contents AND And_Mask) OR (Or_Mask AND (NOT And_Mask))`. Notes: if Or_Mask is 0 the result is the current contents ANDed with And_Mask; if And_Mask is 0 the result equals Or_Mask.
Example: register 5 (address 0x0004), And 0xF2, Or 0x25, current 0x12 -> 0x17. Request `16 00 04 00 F2 00 25`; response identical.
Response: echo of request, returned after the register is written.
Exception: 0x96, codes 01/02/03/04.
Validation (Fig. 26): FC supported -> 01; reference address OK -> else **02**; AND_Mask OK AND OR_Mask OK -> else **03**; execute -> else 04. (The figure text is scrambled; the exception code association is as read from positions. The register can be changed by the controller scan after the write, per the notes in §6.16.)
Client notes: echo must equal the request. The read-modify-write is performed by the server as one transaction.

### FC 23 (0x17) Read/Write Multiple Registers (§6.17)
The write operation is performed **before** the read (§6.17, Fig. 27).
Request: FC 0x17; read starting address 2; quantity to read 2; write starting address 2; quantity to write 2; write byte count 1 (= 2 x N); write registers value N x 2.
Response: FC 0x17; byte count 1 (= 2 x N'); read registers value N' x 2. (N' = quantity to read.)
Limits: request table prints quantity to read "0x0001 to approx. 0x0076" and quantity to write "0x0001 to approx. 0x0076" (the two printed ranges are partly scrambled). The state diagram says `0x0001 <= Quantity of Read <= 0x007D` AND `0x0001 <= Quantity of Write <= 0x0079` AND `Byte Count == Quantity of Write x 2`. See section 8.
Exception: 0x97, codes 01/02/03/04.
Validation (Fig. 27): FC supported -> 01; read quantity AND write quantity AND byte count -> else **03**; read start OK AND read start+qty OK AND write start OK AND write start+qty OK -> else **02**; execute (write before read) -> else 04.
Example: read 6 registers from register 4 (address 3), write 3 registers at register 15 (address 0x000E): request `17 00 03 00 06 00 0E 00 03 06 00 FF 00 FF 00 FF`; response `17 0C 00 FE 0A CD 00 01 00 03 00 0D 00 FF`.
Client notes: byte count in response == 2 x read quantity. If read and write ranges overlap, the read sees the written data (write precedes read).

### FC 24 (0x18) Read FIFO Queue (§6.18)
Request (3 bytes): FC 0x18; FIFO pointer address 2 bytes (0x0000..0xFFFF).
Response: FC 0x18; byte count **2 bytes** (quantity of bytes to follow, including the FIFO count bytes and value bytes, excluding the error check); FIFO count 2 bytes; FIFO value registers N x 2 bytes (N = FIFO count). "Up to 32 registers can be read: the count, plus up to 31 queued data registers" (§6.18). Queue count excludes the count register. The function reads but does not clear the queue.
Exception: 0x98, codes 01/02/03/04. "If the queue count exceeds 31, an exception response is returned with an error code of 03 (Illegal Data Value)" (§6.18).
Validation (Fig. 28): FC supported -> 01; FIFO pointer address in 0x0000..0xFFFF -> else **02** (as printed); FIFO count <= 31 -> else **03**; execute -> else 04. (The figure shows the address test with exception 02 and the count test with exception 03.)
Maximum response PDU (derived): 1 + 2 + 2 + 31 x 2 = 67 bytes.
Example: pointer 0x04DE (1246): request `18 04 DE`; response `18 00 06 00 02 01 B8 12 84` (byte count 6, FIFO count 2, values 0x01B8, 0x1284 from registers 1247, 1248).
Client notes: byte count must equal 2 + 2 x FIFO count; FIFO count must be <= 31.

### FC 43 (0x2B) Encapsulated Interface Transport (§6.19)
- A tunnel for requests of defined interfaces inside Modbus PDUs. The MEI Type byte dispatches to the interface (§6.19). "any specific behavior or policy required by the interface must be provided by the interface".
- Currently available MEI types: 13 (0x0D, CANopen General Reference, licensed to CiA, §6.20) and 14 (0x0E, Device Identification, §6.21). MEI types 0-12 and 15-255 are reserved (§6.19, Annex A).
- Generic layout: Request: FC 0x2B (1), MEI type (1), MEI type specific data (n). Response: FC 0x2B, MEI type, specific data. Error: function code 0xAB, **MEI type 0x0E**, exception code 01, 02, 03 or 04 (as printed; the extra MEI type byte in the exception PDU is only shown for FC 43; see section 8). The request table prints MEI type 0x0E only as an example of the value.
- MEI 13 (§6.20): the command "will have the 256 Byte limitation in both the Request and the Response message"; the format is defined elsewhere (Annex B points to the MODBUS-IDA / CiA sites). Nothing of the format is specified in this document.

### FC 43 / MEI 14 (0x2B / 0x0E) Read Device Identification (§6.21)
Purpose: read identification and descriptive information of a remote device "only" (read-only). The interface is an address space of addressable objects identified by an Object Id (§6.21).
Three categories of objects:
- **Basic**: mandatory - VendorName, ProductCode, MajorMinorRevision.
- **Regular**: standard-defined, optional.
- **Extended**: optional, private, device-dependent.
Object table (§6.21; the table is garbled in the text; category boundaries below are read from the layout and the Basic description in the prose):
| Object Id | Name | Type | M/O | Category |
|---|---|---|---|---|
| 0x00 | VendorName | ASCII string | Mandatory | Basic |
| 0x01 | ProductCode | ASCII string | Mandatory | Basic |
| 0x02 | MajorMinorRevision | ASCII string | Mandatory | Basic |
| 0x03 | VendorUrl | ASCII string | Optional | Regular |
| 0x04 | ProductName | ASCII string | Optional | Regular |
| 0x05 | ModelName | ASCII string | Optional | Regular |
| 0x06 | UserApplicationName | ASCII string | Optional | Regular |
| 0x07 - 0x7F | Reserved (printed as "Reserved", optional) | | Optional | Regular |
| 0x80 - 0xFF | Private objects, "product dependent" | device dependent | Optional | Extended |
Request (4 bytes): FC 0x2B; MEI type 0x0E; Read Device ID code 1 byte (01, 02, 03 or 04); Object Id 1 byte (0x00..0xFF).
Read Device ID codes:
- 01: basic device identification (**stream** access)
- 02: regular device identification (stream)
- 03: extended device identification (stream)
- 04: one specific object (**individual** access)
Response: FC 0x2B; MEI type 0x0E; Read Device ID code (same as request); Conformity level (1); More follows (1); Next object Id (1); Number of objects (1); then a list of objects each = Object Id (1), Object length (1), Object value (length bytes).
Conformity level values: 0x01 basic (stream only), 0x02 regular (stream only), 0x03 extended (stream only), 0x81 basic (stream and individual), 0x82 regular (stream and individual), 0x83 extended (stream and individual).
More Follows (stream codes 01-03): 0x00 no more objects; 0xFF other objects are available and further transactions are required. For code 04 it "must be set to 00".
Next Object Id: if More Follows = 0xFF, the Id of the next object to ask for; if 0x00, "must be set to 00 (useless)".
Number Of Objects: objects returned in this response (for individual access = 1).
Multi-transaction mechanism: "For the first transaction, the client must set the Object Id to 0... For the following transactions, the client must set the Object Id to the value returned by the server in its previous response." An object is indivisible; "any object must have a size consistent with the size of transaction response" (§6.21).
Server rules:
- Illegal Read Device ID code -> exception **03**.
- Stream access with an Object Id that matches no known object -> the server responds as if object 0 were requested (restart at the beginning).
- Individual access (code 04) with an unknown Object Id -> exception **02** (Illegal data address).
- If the requested description level is higher than the device's conformity level, the server "must respond in accordance with its actual conformity level".
Exception: 0xAB with MEI type 0x0E and code 01, 02, 03 or 04 (as printed).
Validation (Fig. 30, positionally garbled): function supported -> else 01; Object Id OK -> else **02**; Read DeviceId code OK -> else **03**; then request processing; "Segmentation required" -> More follows = FF with Next Object ID = XX; else More follows = 00, Next Object ID = 00. No exception 04 is shown in the figure although the exception table lists 04. The figure checks the Object Id before the ReadDevId code, which sits oddly with the text (the Object Id mismatch is only an error for code 04); see section 8.
Examples (§6.21): (1) basic identification in one response: request `2B 0E 01 00`, response `2B 0E 01 <conf> 00 00 03 00 16 "Company identification" 01 0D "Product code XX" 02 05 "V2.11"` (values printed out of order by the conversion; read from the field list). (2) Two transactions: first response carries objects 0x00 (len 0x16) and 0x01 (len 0x1C) with More Follows = FF and Next Object Id = 02; the second request has Object Id = 02 and returns object 0x02 "V2.11" with More Follows = 00. The garbled text shows the second request with Read Dev Id code 02 (should logically be 01, same as the first); that is a conversion/printing issue or a spec typo.
Client notes: loop while More Follows == 0xFF using Next Object Id; parse objects defensively (each length byte, total PDU <= 253); check ReadDevId code echo; use conformity level (bit 7 = individual access supported) to decide whether code 04 is allowed.

---

## 4. Exception codes (§7, "MODBUS Exception Codes")

The table's name and meaning columns are interleaved by the conversion; codes and names are read from the list, meanings matched in order.

| Code | Name | Meaning (§7) |
|---|---|---|
| 01 | ILLEGAL FUNCTION | Function code in the query is not an allowable action for the server. May be because it applies only to newer devices and is not implemented, or the server is in the wrong state to process the request (e.g. unconfigured and asked for register values). |
| 02 | ILLEGAL DATA ADDRESS | Data address in the query is not allowable for the server. "More specifically, the combination of reference number and transfer length is invalid." Example: controller with 100 registers - offset 96, length 4 succeeds; offset 96, length 5 gives exception 02. |
| 03 | ILLEGAL DATA VALUE | A value in the query data field is not allowable. Indicates a fault in the structure of the remainder of a complex request, e.g. the implied length is incorrect. It "specifically does NOT mean that a data item submitted for storage in a register has a value outside the expectation of the application program". |
| 04 | SLAVE DEVICE FAILURE | An unrecoverable error occurred while the server was attempting the requested action. |
| 05 | ACKNOWLEDGE | Specialized use with programming commands. Server accepted the request and is processing it, but a long time is required; returned to prevent a client timeout; the client can then issue a Poll Program Complete message to learn if processing is finished. (The Poll Program Complete message is not defined in this document.) |
| 06 | SLAVE DEVICE BUSY | Specialized use with programming commands. Server is processing a long-duration program command; the client "should retransmit the message later when the server is free". |
| 08 | MEMORY PARITY ERROR | Specialized use with FC 20 and 21 and reference type 6: the extended file area failed a consistency check. Server attempted to read a record file but detected a parity error in memory; the client can retry, but service may be required on the server. |
| 0A | GATEWAY PATH UNAVAILABLE | Specialized use with gateways: the gateway was unable to allocate an internal communication path from the input port to the output port. Usually means the gateway is misconfigured or overloaded. |
| 0B | GATEWAY TARGET DEVICE FAILED TO RESPOND | Specialized use with gateways: no response was obtained from the target device. Usually means the device is not present on the network. |

- **Code 07 (Negative Acknowledge) is not in the table**, but §6.10 (event log bits) and §6.8.1 (Return Slave NAK Count) refer to a NAK exception, and §6.10 refers to "Exception Code 7" for "Slave Program NAK Exception Sent". Codes 09, 0C and above are not defined in this document.
- Four possible outcomes of a request (§7): normal response; no response if the server did not receive the request (comm error); no response if the server received it but detected a communication error (parity, LRC, CRC, ...) - "the client program will eventually process a timeout condition"; exception response if the request was received without error but cannot be handled.
- Which exception per FC (from the per-FC diagrams): 01/02/03/04 for FC 01-06, 15, 16, 22, 23, 24, 43/14; 01 or 04 for FC 07, 11, 12, 17; 01/03/04 for FC 08; 01/02/03/04/08 for FC 20, 21.
- Exception 05/06 appear in the generic diagram under "Execute MB function" (§4.5, Fig. 9: ExceptionCode_4_5_6).
- The "client should retransmit later" advice is stated only for code 06 (busy). Timeouts: the spec says "It is desirable to manage a time out in order not to indefinitely wait for an answer which will perhaps never arrive" (§4.1 note) and gives no timeout value.

---

## 5. Server transaction processing model (§4.5, Fig. 9)

Generic server state machine (Fig. 9, text of the figure is positionally garbled but the states are):
1. Wait for a MB indication (request).
2. Receive MB indication -> **Validate function code**. Invalid -> ExceptionCode 01, send exception response.
3. Valid -> **Validate data address**. Invalid -> ExceptionCode 02, send exception response.
4. Valid -> **Validate data value**. Invalid -> ExceptionCode 03.
5. Valid -> **Execute MB function**. Failure -> ExceptionCode 04 (or 05 or 06 per the figure label "ExceptionCode_4_5_6").
6. Valid -> send MODBUS response.

Per §4.5: "Once the request has been processed by a server, a MODBUS response using the adequate MODBUS server transaction is built." Positive response: response function code = request function code. Exception response: exception function code = request function code + 0x80, with an exception code giving the reason.
**Important detail from the per-function diagrams (Figs. 11-28):** all of them test the data *value/quantity/byte count* (-> 03) before the address (-> 02), contrary to the box order drawn in Fig. 9. Per-FC order is in section 3. FC 22 and FC 24 are exceptions as noted: FC 22 tests address (02) before masks (03); FC 24 tests pointer (02) before count (03). FC 08 tests function AND sub-function (01) before data (03).
Conditions in which a server sends no response at all (from the text): communication error detected in the received request (parity, LRC, CRC) (§7); FC 08 sub 04 Force Listen Only Mode (§6.8.1); FC 08 sub 01 when already in Listen Only Mode (§6.8.1); Listen Only Mode in general (§6.8.1). Broadcast addressing is not described in this document except in the listen-only and event-log text ("addressed to it or broadcast", §6.8.1, §6.10 "Broadcast Received" bit).
Gateways: the spec says only that gateways "allow a communication between several types of buses or network using the MODBUS protocol" (§3) and defines exceptions 0A and 0B for them (§7). Routing/addressing behaviour of gateways is not specified here.

---

## 6. Client-side validation summary (derived from the field layouts)

For each request the client should check the response in this order:
1. Transport framing valid (CRC/LRC/MBAP) and address/transaction id matches (outside this spec).
2. Response FC == request FC, or == request FC | 0x80 (exception). If MSB set: exactly one more byte (exception code), PDU length 2 (3 for FC 43 per the printed table); report the code. Any other FC -> protocol error. (§4.1, §7)
3. Per FC, normal response structure:

| FC | Check |
|---|---|
| 01/02 | byte count == ceil(Q/8); PDU length == 2 + byte count |
| 03/04 | byte count == 2Q; PDU length == 2 + byte count |
| 05 | PDU length 5; address and value equal request |
| 06 | PDU length 5; address and value equal request |
| 07 | PDU length 2 |
| 08 | PDU length >= 3; sub-function equals request; data equals request for sub 00, 01, 03, 0A, 14; data length 2 for counter sub-functions; none expected for sub 04 |
| 11 | PDU length 5 |
| 12 | byte count == 6 + events; events <= 64; PDU length == 2 + byte count |
| 15 | PDU length 5; address and quantity equal request |
| 16 | PDU length 5; address and quantity equal request |
| 17 | byte count == PDU length - 2 (content device specific) |
| 20 | response data length == PDU length - 2; per sub-response length byte consistent; ref type 6 |
| 21 | identical to request |
| 22 | identical to request |
| 23 | byte count == 2 x read quantity; PDU length == 2 + byte count |
| 24 | byte count == 2 + 2 x FIFO count; FIFO count <= 31; PDU length == 3 + byte count (byte count is 2 bytes) |
| 43/14 | MEI type 0x0E; ReadDevId code equals request; objects parse within PDU; Number Of Objects consistent; More Follows in {00, FF} |

4. A timeout is a normal outcome when the server saw a communication error or is in listen-only mode (§7, §6.8.1).

---

## 7. Implementation notes for MinModbus (author's analysis, NOT extracted facts)

These are my notes on a no-heap, small-RAM AVR implementation of server and client, based on the facts above.

**PDU buffer size.** The maximum PDU is 253 bytes (§4.1). A single shared PDU buffer of 253 bytes serves all function codes for both roles. Largest worst-case PDUs (derived):
| FC | Request | Response |
|---|---|---|
| 01/02 | 5 | 252 (Q = 2000) |
| 03/04 | 5 | 252 (Q = 125) |
| 15 | 252 (Q = 1968) | 5 |
| 16 | up to 253-ish; with 123 registers 252 | 5 |
| 23 | up to 252 (W = 121) | 252 (R = 125) |
| 20/21 | up to 247 | up to 247 |
| 24 | 3 | 67 |
| 12 | 1 | up to 72 |
| 43/14 | 4 | up to 253 (stream) |
So a 253-byte PDU buffer is the minimum to support the full spec; the ADU buffer is 256 (serial) or 260 (TCP; derived: 253 + 7). RTU and ASCII differ in the transport buffer, not the PDU: ASCII needs a larger raw buffer if frames are held as characters (every byte is two ASCII characters plus start/LRC/CR/LF - the ASCII framing is not in this spec, so check the serial line spec).
A server may reduce the buffer by capping quantities (e.g. 16 registers) and returning exception 03 for larger requests; the spec's stated limits are maxima, and the spec says nothing about a device refusing less than the maximum, but any such cap must be documented as a deviation. A client limited by a small buffer simply issues smaller requests.
In-place processing: FC 01/02/03/04 responses can be built in the request buffer, since the request is only 5 bytes and is validated first; FC 05/06/15/16/22 responses echo or truncate the request; FC 23 needs both the write data (from the request) and the read data (response) - write before read (§6.17), so building the response over the request buffer is safe if the write is executed first and the response is built only after.

**Server-side items.**
- Validation order for every FC: supported FC (01) -> value/quantity/byte count (03) -> address range including start + quantity (02) -> execute (04), with the FC 22/24/08 variations listed above. Use 32-bit (or checked 16-bit) arithmetic for `start + quantity` (addresses go to 65535; the spec's example in §7 says start+qty overflow beyond the table is exception 02).
- Exceptions only for requests that were received and valid at the transport level; CRC/LRC errors and unknown addresses give no response at all (§7).
- FC 05: accept exactly 0x0000 and 0xFF00; otherwise 03.
- FC 15/16/23: byte count field must be consistent with the quantity, else 03 - do not trust the byte count to read beyond the PDU. Also check the actual PDU length matches (the spec's diagrams check the byte count against the quantity; a length check against the received PDU is a sensible extra).
- FC 08 requires counters (bus message, CRC error, exception, slave message, no response, NAK, busy, overrun) - each is a 16-bit RAM variable (14 bytes of counters plus diagnostic register, listen-only flag, delimiter); FC 11 and 12 need the event counter and an event log up to 64 bytes. These serial-only functions should be optional (compile-time) for flash and RAM reasons; they do not apply to TCP (marked "Serial Line only").
- FC 07, 17 need user hooks (exception status byte; slave id / run indicator / additional data).
- FC 20/21/24 need an application callback interface (records / FIFO) rather than the flat register table; they are optional and costly. FC 22 and 23 can be built from read/write register primitives, but FC 22 is a read-modify-write that must be atomic with respect to the application.
- FC 43/14 needs a flash table of objects. Mandatory minimum is objects 0x00, 0x01, 0x02. Support for stream access code 01 is the minimum; if the table is small enough to fit one response (limit 253 bytes), "More Follows" is always 0x00 and no segmentation is required. Individual access (04) is optional and signalled by conformity level bit 7 (0x81..0x83).
- Exceptions 05/06 can be used by a server needing time (programming commands); 0A/0B only by a gateway.
- Listen-only mode is serial-only state and requires the "no response" path.

**Client-side items.**
- A client must keep the request parameters (FC, address, quantity, MEI/sub-function) until the response is checked - because the response does not contain them for FC 01-04, 23, 24 (only the byte count) - and verify against them (section 6).
- Timeout handling: the spec gives no timeout value (§4.1 note); the client must define one. Exception 06 (busy) suggests retransmitting later; 05 (acknowledge) is followed by a "Poll Program Complete" which this document does not define.
- Be tolerant to an extra exception form for FC 43 (3 bytes with MEI type).
- On the bit/register mapping: the client API should expose 0-based PDU addresses (§4.4) and document the offset to the 1-based "data model" numbers that users often quote (e.g. 40001), which is outside this spec (the 4xxxx style notation is not in the document).
- A client can reuse the server's PDU encoders/decoders: both use the same layouts, with request and response swapped. The same field table (FC -> request layout, response layout, size limits) can drive both roles and a gateway.
- Streaming read (FC 03 with 125 registers) means the client may either copy the data out of the PDU buffer or hand a pointer into the buffer to the caller; both avoid extra buffers.

**Gateway (not specified in this document).** Gateway support is limited to exceptions 0A/0B (§7) and the statement in §3. In a gateway, the PDU is carried unchanged between the two ADU formats; since max PDU is the same (253) for serial and TCP, no re-fragmentation is needed. The unit-id/address mapping is in the other specs.

---

## 8. Ambiguities and conversion problems

1. **Function table in §5.1** is badly garbled (columns interleaved, e.g. Mask Write Register appears next to "16 10 6.12"). Use §6 headings.
2. **FC 16 quantity limit.** Text: "1 to approx. 120 registers" (§6.12); request table: 0x0001..0x0078 (120); response table: "1 to 123 (0x7B)"; state diagram: 0x0001..0x007B (123). 123 x 2 = 246 data bytes, request PDU = 252 <= 253, so 123 (0x7B) is the largest that fits the PDU (derived). The 120/0x78 figure is the older value; the diagram and the arithmetic favour 0x7B. A server should accept up to 123; a client conservative about older devices uses <= 120.
3. **FC 23 limits.** Table: read and write quantity "0x0001 to approx. 0x0076" (118); diagram: read <= 0x007D (125), write <= 0x0079 (121). The diagram values are the PDU-fit maxima (derived: read response 2+2x125 = 252; write request 10+2x121 = 252). The 0x76 value contradicts them.
4. **FC 04 quantity**: text says "1 to approx. 125", table says 0x0001..0x007D (125); consistent. FC 03: 125.
5. **FC 06 value range**: table prints "0x0000 or 0xFFFF" (which reads like only two values) while the diagram tests `0x0000 <= value <= 0xFFFF` (any value). Read as the full 16-bit range.
6. **FC 05**: the table of coil values reads "0x0000 or 0xFF00"; consistent with the text.
7. **FC 20 response lengths**: both "Resp. data length" and "File resp. length" are printed with range 0x07..0xF5; the minimum/maximum for a sub-response length (1 + 2N) is not derivable from the text; the printed range is likely copied from the request.
8. **FC 20/21 exception 08**: printed in a scrambled column ("01 or 02 or 03 or 04 or 08" for FC 21, a lone "08" for FC 20). Both listed here.
9. **FC 20/21 diagram**: exception 03 vs 02 positions are ambiguous in the text version of Figs. 24 and 25.
10. **FC 21 file number range**: printed 0x0000..0xFFFF for file numbers and "0x0000 to 0xFFFFF" (five F's, a typo) in the response table; FC 20 prints file number 0x0000..0xFFFF. Record number 0x0000..0x270F is consistent.
11. **FC 24 diagram**: shows FIFO pointer check -> 02 and FIFO count > 31 -> 03; the first test text reads "0x0000 <= FIFO Pointer Address <= 0xFFFF", which can never fail for a 16-bit field; the 02 is for a non-existent pointer address.
12. **FC 12 example**: the narrative states event byte 0x20 means "Listen Only Mode entered", whereas the definition says that event is stored as 0x04. The example's response bytes are scrambled; I did not resolve this (the spec is inconsistent or the example is for a different encoding).
13. **FC 17 table** is garbled: sizes of "Slave ID" and "Additional data" are only "device specific".
14. **Read Device ID object table and examples** are column-scrambled. The Regular/Basic category boundary at 0x02/0x03 is inferred from the layout and the "Basic: VendorName, Product code, and revision number" sentence. Example values (conformity level, number of objects, second request code) are interleaved and partly unreadable; the second transaction's request is printed with Read Dev Id code 02 but the response says 01.
15. **FC 43 exception PDU**: printed as {0xAB, MEI type 0x0E, exception code} (3 bytes) in §6.19 and §6.21, unlike all other exceptions (2 bytes). §7's general rule says the exception PDU is just FC + exception code. Treat the 3-byte form as the spec-printed one for FC 43 but see how the Modbus TCP/serial guides handle it (not in this document).
16. **Read Device ID, Fig. 30 order**: Object Id is checked (02) before the ReadDevId code (03) in the figure, but the text says that for stream access an unknown Object Id restarts at object 0, and only individual access (code 04) gives 02. Exception 04 is not drawn although §7's table implies it can apply.
17. **Exception 07** (NAK) is referenced (§6.10) but missing from the exception table (§7).
18. **Fig. 9 generic state diagram** order (address before value) is inconsistent with the per-FC figures (value before address). Per-FC order used.
19. **Reserved sub-function lists**: Annex A lists FC 8 sub 19 and 21-65535 as reserved but §6.8.1 additionally lists 5-9 as reserved.
20. **Typo in §4.1**: `mb_excep_rsp_pdu = {function_code, request_data}` should be `{exception-function_code, exception_code}`.
21. **Version**: the title page says V1.1a, headers on later pages say V1.1; page footers dated June 4, 2004.
22. **Missing from this document** (not covered, do not infer): MBAP header format, RTU framing/CRC/inter-frame timing, ASCII framing/LRC, broadcast semantics, server address ranges, response timeouts, retries, Poll Program Complete, behaviour of gateways beyond exceptions 0A/0B, the CANopen (MEI 13) PDU format, the meaning of "program command" exceptions 05/06.
23. **Character encoding**: the source file contains Windows-1252 bytes; bullet symbols show as U+FFFD. No numeric content is affected.
