# PI-MBUS-300 Rev. J (Modicon Modbus Protocol Reference Guide, June 1996): implementer's extract

Source: `.work/standards/text/PI_MBUS_300.txt` (PDF-to-text, 4380 lines, read completely).
Page citations are the guide's printed page numbers ("p.9"), with chapter or appendix name. Section 7 and 8 are the extractor's own observations and are marked as such. All other sections restate the source only.
Hex values in the source figures are often scrambled by the conversion; where an example is reconstructed here it is marked "(reconstructed)". See section 9.

Scope reminder: this guide is serial only (ASCII/RTU) plus a mention of Modbus Plus/MAP embedding. It has no Modbus TCP.

---

## 1. Transaction model, framing, timing

### 1.1 Master/slave model (Ch.1, pp.4-5)
- Only one device (the master) initiates transactions ("queries"). Slaves answer ("responses") or act on the query (p.4).
- Master can address one slave or broadcast to all slaves. Slaves return a response to individually addressed queries. "Responses are not returned to broadcast queries" (p.4).
- On peer-to-peer networks (Modbus Plus, MAP) a controller can be master in one transaction and slave in another, with "multiple internal paths ... to allow concurrent processing of master and slave transactions". At the message level the master-slave principle still applies: whoever originates a message is the master (pp.4-5).
- Query contains: device (or broadcast) address, function code, data bytes, error check. Normal response echoes the function code (p.5, p.10).
- Four possible outcomes of a query, except broadcast (App. A, p.94):
  1. Received OK and handled: normal response.
  2. Not received due to a communication error: no response; master times out.
  3. Received but with a communication error (parity, LRC or CRC): no response; master times out.
  4. Received OK but cannot be handled (e.g. non-existent coil/register): exception response.
- "If the slave detects a transmission error, the message will not be acted upon. The slave will not construct a response" (p.14). A message to a non-existent slave "will also cause a timeout" (p.14).
- Master timeout: "The master is configured by the user to wait for a predetermined timeout interval before aborting the transaction. This interval is set to be long enough for any slave to respond normally" (p.14). No numeric timeout is given anywhere. The only quantitative help is the transaction-timing estimate in App. B (section 1.5 below).
- Handling of exception responses is the master application's responsibility: "post subsequent retries of the message, ... try diagnostic messages to the slave, and ... notify operators" (p.11).
- Serial mode and parameters (baud, parity, ASCII/RTU) "must be the same for all devices on a Modbus network" (p.6).

### 1.2 ASCII mode (Ch.1 pp.6, 8-9, 12-13, 15)
- Each 8-bit byte is sent as two ASCII characters, hex digits "0-9, A-F" (p.6, p.8). The source never says upper vs. lower case explicitly; it only lists `A-F`.
- Character format: 1 start bit, 7 data bits LSB first, 1 parity bit (even/odd) or none, 1 stop bit if parity is used, 2 stop bits if no parity (p.6, Fig.5 p.13).
- Frame (Fig.3, p.8): `:` (3A hex), ADDRESS (2 chars), FUNCTION (2 chars), DATA (n chars), LRC (2 chars), CR LF (0D 0A).
- Receivers watch continuously for the colon; when one arrives, each device decodes the next field (address) to see if it is addressed (p.8).
- Inter-character gap: "Intervals of up to one second can elapse between characters within the message. If a greater interval occurs, the receiving device assumes an error has occurred" (p.8). The advantage of ASCII is stated as allowing intervals of up to one second between characters (p.6).
- The LRC covers the message contents excluding the colon and the CRLF (pp.12, 15).
- Special (584 and 984A/B/X only): an ASCII message "can normally terminate after the LRC field without the CRLF characters being sent. An interval of at least one second must then occur", and the controller then treats the message as terminated normally (p.9; repeated p.108).
- Diagnostic 08/03 "Change ASCII Input Delimiter" lets the master replace "the default LF character" as end-of-message delimiter (p.81). See section 4.
- App. B note for 584/984A/B/X (p.108): in ASCII mode avoid "zero data length" messages or messages with no device address, e.g. `: CR LF` (colon, CR, LF); "Random port lockups can occur" with such messages.

### 1.3 RTU mode (Ch.1 pp.7, 9, 12-13)
- Each 8-bit byte holds two 4-bit hex characters (p.7). "Each message must be transmitted in a continuous stream" (p.7).
- Character format: 1 start bit, 8 data bits LSB first, 1 parity bit (even/odd) or none, 1 stop bit if parity is used, 2 stop bits if no parity (p.7, Fig.6 p.13).
- Frame (Fig.4, p.9): START (silent T1-T2-T3-T4), ADDRESS 8 bits, FUNCTION 8 bits, DATA n x 8 bits, CRC 16 bits, END (silent T1-T2-T3-T4).
- Timing statements (p.9), verbatim in substance:
  - A message starts with "a silent interval of at least 3.5 character times", "most easily implemented as a multiple of character times at the baud rate that is being used".
  - A message ends with "a similar interval of at least 3.5 character times". "A new message can begin after this interval."
  - "The entire message frame must be transmitted as a continuous stream. If a silent interval of more than 1.5 character times occurs before completion of the frame, the receiving device flushes the incomplete message and assumes that the next byte will be the address field of a new message."
  - "If a new message begins earlier than 3.5 character times following a previous message, the receiving device will consider it a continuation of the previous message. This will set an error, as the value in the final CRC field will not be valid for the combined messages."
- Devices monitor the bus continuously, including during silent intervals, and decode the address field when it arrives (p.9).
- The guide gives no special fixed-time rule for high baud rates; it only says "multiple of character times". A "character time" is not numerically defined beyond the bit format (in the formats listed: RTU is 11 bits per character either way, 1+8+1+1 or 1+8+2; ASCII is 10 bits, 1+7+1+1 or 1+7+2; this is my arithmetic from the listed formats).

### 1.4 Parity (Ch.1 pp.14-15)
- Parity (even/odd/none) is optional per character. If used, the 1-bits in the data portion (7 for ASCII, 8 for RTU) are counted and the parity bit is set to give an even or odd total (p.14).
- Receiver sets an error if the count is wrong; all devices must be configured for the same parity method (p.15).
- Frame check (LRC/CRC) "is applied regardless of any parity check method used" (pp.15-16).
- "Both the character check and message frame check are generated in the master device ... The slave device checks each character and the entire message frame during receipt" (p.14).

### 1.5 Transaction timing estimate (App. B, pp.106-107)
Sequence: master composes message; master modem RTS/CTS checked (A); query transmitted (B); slave processes (C)(D); slave computes error check (E); slave modem RTS/CTS checked (A); response transmitted (B); master acts on response (p.106).
- (A) RTS/CTS jumpered together: negligible; J478 modems: about 5 ms.
- (B) Transmission time: `Time (ms) = 1000 x (character count) x (bits per character) / (baud rate)`.
- (C) Controller processes Modbus at the end of the scan. Worst case one scan time, average 0.5 scan time. Service time per port: 484 about 1.5 ms; 584/984 about 1.5 ms per port, serviced sequentially from port 1; 184/384 0.5 ms to about 6.0 ms (100 registers) or 7.0 ms (800 coils); programming panel in use locks the Modbus port (p.107). (Controller-specific, not generally useful.)
- (D) Functions 1-4, 15, 16 may request more data than can be handled in one service period; the slave buffers and finishes over later scans. Per-service-period capacity (discretes/registers): Micro 84: 16/4; 184/384: 800/100; 484: 32/16; 584: 64/32; 984A/B/X: 64/32; 984-X8X: 1000/125 (p.107). 884 examples: read 768 coils 14 scans; read 256 inputs 7 scans; read 125 output regs 5 scans; read 125 input regs 8 scans; force single coil 3 scans; preset regs 3 scans; force 768 coils 18 scans; preset 100 regs 10 scans (p.107).
- (E) LRC calculation time under 1 ms; CRC about 0.3 ms per 8 bits (as written) of data to be returned (p.107). "0.3 ms for each 8 bits" is ambiguous (per byte?); the unit is as printed.
- 584/984A/B/X: when both Modbus ports 1 and 2 are used, max allowable combined baud rate is 19,200 (p.108).

---

## 2. Address model

### 2.1 Slave (device) address (Ch.1 p.10)
- Address field: 2 ASCII chars or 8 bits RTU.
- "Valid slave device addresses are in the range of 0 - 247 decimal. The individual slave devices are assigned addresses in the range of 1 - 247."
- Slave puts its own address in the response so the master knows who answered.
- Address 0 is the broadcast address "which all slave devices recognize". On higher-level networks broadcast may be disallowed or replaced (Modbus Plus uses a shared global database updated with each token rotation).
- Broadcast per function (Ch.2): supported (stated "When broadcast, the function ... in all attached slaves") for FC05 (p.32), FC06 (p.34), FC15 (p.44), FC16 (p.46). "Broadcast is not supported" for FC01, 02, 03, 04, 07, 08, 11, 12, 17, 20, 21, 22, 23, 24 (FC08 p.74; others in their Description). The guide says nothing about broadcast for FC 09/10/13/14/18/19 (no detail sections).
- In Listen Only Mode the slave still monitors addressed and broadcast messages, takes no action and sends no response (p.81).
- Slave NAK/busy/message counters are defined as "addressed to the slave" (FC08 sub 14-18, pp.83-84); "Slave Message Count" includes broadcast (p.83).

### 2.2 Data addressing (Ch.2 p.18; each function description)
- "All data addresses in Modbus messages are referenced to zero. The first occurrence of a data item is addressed as item number zero."
- Examples given: coil 1 is address 0000; coil 127 is 007E hex (126); holding register 40001 is address 0000 ("the 4XXXX reference is implicit" because the function code selects the table); holding register 40108 is 006B hex (107).
- Reference types (from function descriptions): 0X coils (FC01, 05, 15); 1X discrete inputs (FC02); 3X input registers (FC04); 4X holding registers (FC03, 06, 16, 22, 23, 24); 6XXXXX extended memory file registers (FC20, 21).
- Extended register (6XXXXX) addressing differs: "The lowest Extended Register is addressed as register 'zero' (600000). The lowest Holding Register is addressed as register 'one' (40001)" (pp.58, 62); each file except the last contains 10,000 registers addressed 0000-270F hex (0000-9999 decimal).
- Numerical convention: text uses decimal; figures use hex (p.18).
- Byte Count in ASCII mode counts 8-bit data items, not ASCII characters (ASCII uses 2 chars per item). "Use a Byte Count value that equals the count of 8-bit bytes in your message data. The value is exclusive of all other field contents, including the Byte Count field" (pp.18-19).
- Words: for register data "the first byte contains the high order bits and the second contains the low order bits" (p.29), i.e. big-endian. Coil and input bit packing: LSB of first byte is the first addressed item, increasing toward MSB then next byte; unused high bits of the last byte zero-filled (p.25, p.27, p.44).

### 2.3 Function-code field (p.10)
- 2 ASCII chars or 8 bits. "Valid codes are in the range of 1 - 255 decimal" (as written; but see exception rule below, which uses the MSB, so codes are effectively below 80 hex: "All function codes have a most-significant bit (MSB) of 0 (their values are all below 80 hexadecimal)" p.94).
- Some codes apply to all controllers, some to certain models, others are "reserved for future use" (p.10).

---

## 3. Function codes defined by the guide

Chapter 2 table, pp.22-23 ("Y supported / N not supported"; columns 384, 484, 584, 884, M84, 984). The conversion mangled the column alignment; where I give support, it is read from the garbled rows and is only reliable for rows where all six letters are the same (marked [all]). Decimal codes; hex in parentheses.

| FC | Name (guide) | Detail section | Generic use? | Support per table |
|---|---|---|---|---|
| 01 | Read Coil Status | p.24 | yes | all |
| 02 | Read Input Status | p.26 | yes | all |
| 03 | Read Holding Registers | p.28 | yes | all |
| 04 | Read Input Registers | p.30 | yes | all |
| 05 | Force Single Coil | p.32 | yes | all |
| 06 | Preset Single Register | p.34 | yes | all |
| 07 | Read Exception Status | p.36 | yes (simple) | all |
| 08 | Diagnostics | Ch.3 pp.74-91 | yes (subset) | per sub-function, p.76 |
| 09 | Program 484 | none | NO, 484 only | 484 only |
| 10 (0A) | Poll 484 | none | NO, 484 only | 484 only |
| 11 (0B) | Fetch Comm. Event Ctr. | p.38 | yes | 384, 584, 984 (table row reads `Y N Y N N Y`) |
| 12 (0C) | Fetch Comm. Event Log | p.40 | yes | 384, 584, 984 |
| 13 (0D) | Program Controller | none | NO, controller programming | 384, 584, 984 (`YNYNNY`) |
| 14 (0E) | Poll Controller | none | NO, controller programming | 384, 584, 984 |
| 15 (0F) | Force Multiple Coils | p.44 | yes | all |
| 16 (10) | Preset Multiple Registers | p.46 | yes | all |
| 17 (11) | Report Slave ID | p.48 | yes (but see below) | all |
| 18 (12) | Program 884/M84 | none | NO, 884/M84 only | 884, M84 (`NNNYYN`) |
| 19 (13) | Reset Comm. Link | none | NO, 884/M84 only | 884, M84 |
| 20 (14) | Read General Reference | p.58 | niche (extended memory files) | 584, 984 |
| 21 (15) | Write General Reference | p.62 | niche | 584, 984 |
| 22 (16) | Mask Write 4X Register | p.66 | yes (useful) | 984-785 only (note 1, p.23) |
| 23 (17) | Read/Write 4X Registers | p.68 | yes (useful) | 984-785 only |
| 24 (18) | Read FIFO Queue | p.70 | niche | 984-785 only |

FC 09, 10, 13, 14, 18, 19 appear in the support table and in App. B limits tables (13/14 have data size limits there) but the guide has NO detail section and no message layout for them. Only their effect on exception codes 05/06/07 can be inferred (section 5). Do not implement them.

Generic layout conventions (all functions): slave address, function, data..., error check (LRC for ASCII, CRC for RTU). Fields below are in order; multi-byte values big-endian (Hi then Lo).

### FC01 Read Coil Status (p.24-25)
- Request: address; 01; start address Hi, Lo; number of points Hi, Lo. Example slave 17 (0x11), coils 20-56: `11 01 00 13 00 25` (reconstructed from Fig.10: start 0x0013, quantity 0x0025 = 37).
- Response: address; 01; byte count; data bytes. Example `11 01 05 CD 6B B2 0E 1B` (reconstructed from Fig.11). Byte count 05 for 37 coils. Coils packed LSB-first, remaining high bits of last byte zero.
- Quantity limit: no limit is stated in the function section ("Appendix B lists the maximum parameters supported by various controller models"). App. B: 184/384: 800 coils; 484: 512; 584/884/984: 2000; M84: 64 (pp.100-104).
- Broadcast: not supported.

### FC02 Read Input Status (p.26-27)
- Same layout as FC01 with function 02 and 1X inputs. Example slave 17, inputs 10197-10218: `11 02 00 C4 00 16` (reconstructed). Response example `11 02 03 AC DB 35` (reconstructed; byte count 03).
- Limits: 184/384: 800; 484: 512; 584/884/984: 2000; M84: 64.

### FC03 Read Holding Registers (p.28-29)
- Request: address; 03; start Hi, Lo; quantity Hi, Lo. Example slave 17, 40108-40110: `11 03 00 6B 00 03` (reconstructed).
- Response: address; 03; byte count; 2 bytes per register (Hi first). Example `11 03 06 02 2B 00 00 00 64` (reconstructed).
- Limits (App. B): 184/384: 100 registers; 484: 254; 584/884/984: 125; M84: 32.
- The text notes data is scanned at 125 registers/scan for 984-X8X and 32 registers/scan for others, and the response is returned "when the data is completely assembled" (p.29).
- Broadcast: not supported.

### FC04 Read Input Registers (p.30-31)
- Same layout as FC03 with 3X references. Example `11 04 00 08 00 01`; response `11 04 02 00 0A` (reconstructed).
- Limits: 184/384: 100; 484: 32; 584/884/984: 125; M84: 4.

### FC05 Force Single Coil (p.32-33)
- Request: address; 05; coil address Hi, Lo; force data Hi, Lo. `FF 00` = ON, `00 00` = OFF; "All other values are illegal and will not affect the coil" (p.32). Example `11 05 00 AC FF 00` (reconstructed).
- Response: echo of the query after the coil has been forced (p.33).
- Broadcast: supported, forces the same coil reference in all attached slaves.
- Controller note: overrides memory protect and coil disable; forced state valid until logic next solves the coil (p.32). Controller specific semantics.

### FC06 Preset Single Register (p.34-35)
- Request: address; 06; register address Hi, Lo; preset data Hi, Lo. M84 and 484 use a 10-bit value with the six high-order bits zero; all others 16-bit (p.34). Example `11 06 00 01 00 03` (reconstructed).
- Response: echo of query after the register is preset.
- Broadcast: supported.

### FC07 Read Exception Status (p.36-37)
- Request: address; 07 (no data). Response: address; 07; 1 data byte of 8 exception coils, lowest-referenced coil in the LSB. Example data byte 6D (`0110 1101`) (reconstructed `11 07 6D`).
- Which coils: user defined 1-8 for M84, 184/384, 584, 984; 484: coil 257 Battery Status, 258-264 user defined; 884: 761 Battery Status, 762 Memory Protect Status, 763 RIO Health Status, 764-768 user defined (p.36). The table in the text is partly scrambled; the mapping of 761-768 vs 257-264 to 884 vs 484 is a reading of that garbled table. For a generic device these 8 bits are simply application-defined.
- Limits: response is 8 coils (App. B).

### FC08 Diagnostics: see section 4.

### FC11 Fetch Comm Event Counter, FC12 Fetch Comm Event Log: see section 4.4-4.5.

### FC15 (0F) Force Multiple Coils (p.44-45)
- Request: address; 0F; start address Hi, Lo; quantity Hi, Lo; byte count; data bytes (LSB = lowest coil; unused high bits of last byte zero-filled, p.44). Example: 10 coils from coil 20 (0x0013): `11 0F 00 13 00 0A 02 CD 01` (reconstructed; matches the text: data bytes CD 01).
- Response: address; 0F; start address Hi, Lo; quantity Hi, Lo (not an echo of data).
- Broadcast: supported.
- Limits (App. B): 184/384: 800 coils; 484: 800; 584/884/984: 800; M84: 64. Note these are 800, not the larger value the byte-count field would allow.

### FC16 (10) Preset Multiple Registers (p.46-47)
- Request: address; 10; start Hi, Lo; quantity Hi, Lo; byte count; 2 bytes per register. Example two registers from 40002 (0x0001) with values 000A and 0102: `11 10 00 01 00 02 04 00 0A 01 02` (reconstructed from Fig.30; the figure's printed digits are scrambled).
- Response: address; 10; start Hi, Lo; quantity Hi, Lo.
- Broadcast: supported. M84/484: 10-bit values.
- Limits: 184/384: 100 registers; 484: 60; 584/884/984: 100; M84: 32.

### FC17 (11) Report Slave ID (p.48-57)
- Request: address; 11 (no data). Response: address; 11; byte count; slave ID byte; run indicator status byte (00 = OFF, FF = ON); additional data (device specific) (Fig.33, p.49).
- Slave IDs: 0 Micro 84; 1 484; 2 184/384; 3 584; 8 884; 9 984 (p.49).
- Every layout after the first two data bytes is controller specific (184/384 byte count 4 or 74 with the PIB table; 584/984 byte count 9 with machine state/stop code words; Micro 84 byte count 8; 484 byte count 5; 884 byte count 8; pp.50-57). Detailed bit tables are controller specific and not useful for a generic device. For a generic device: ID byte and run indicator are the stable part, rest vendor defined.
- Broadcast: not supported.
- Some inconsistency in the guide: Micro 84 listed with byte count 8 but its table has only 5 numbered bytes (conversion or guide error, p.56).

### FC20 (14) Read General Reference (p.58-61)
- Request: address; 14; byte count; then one or more 7-byte sub-requests: reference type (must be 6); file number Hi, Lo (1-10); starting address Hi, Lo; register count Hi, Lo. Example byte count 0E for two sub-requests (reconstructed): `11 14 0E 06 0004 0001 0002 06 0003 0009 0002`.
- Response: address; 14; total byte count; per sub-response: byte count, reference type (06), register data (2 bytes per register). Example total byte count 0C with two sub-responses of byte count 05 (reconstructed from Fig.35; note 5 bytes = 1 reference-type + 4 data bytes).
- Limit: the whole message must not exceed 256 bytes (p.58; App. B note: "The maximum length of the entire message must not exceed 256 bytes").
- Extended memory files: file number 1-10; each file except the last holds 10,000 registers (0000-270F). Tables of last file/last register by memory size on p.59. Controller specific (584, 984).
- Broadcast: not supported.

### FC21 (15) Write General Reference (p.62-65)
- Request: address; 15; byte count; sub-requests each 7 bytes (type 6, file, start address, register count) followed by 2 bytes per register of data. Response is an echo of the query (p.65). Example byte count 0D for 3 registers in file 4 starting at 7: data 06AF 04BE 100D.
- Message must not exceed 256 bytes. Broadcast not supported.

### FC22 (16) Mask Write 4X Register (p.66-67)
- Request: address; 16; reference address Hi, Lo; And_Mask Hi, Lo; Or_Mask Hi, Lo. Response: echo of the query after writing.
- Algorithm as printed: `Result = (Current Contents AND And_Mask) OR (Or_Mask AND And_Mask)`. This literal form does NOT reproduce the printed example (current 12, And_Mask F2, Or_Mask 25, result 17 hex): it gives (12 AND F2) OR (25 AND F2) = 12 OR 20 = 32 hex. The example only works if the second term uses the complement of And_Mask (the printed line "And_Mask = 0D" is that complement): (12 AND F2) OR (25 AND 0D) = 12 OR 05 = 17 hex. So the guide's formula has almost certainly lost an overbar (NOT) in conversion; the example is consistent with `(Current AND And) OR (Or AND NOT And)`. See section 9.
- Statements: if Or_Mask is zero the result is current AND And_Mask; if And_Mask is zero the result equals Or_Mask (p.66). Both hold for the complemented form, not for the literal printed form.
- Supported in 984-785 only. Broadcast not supported.

### FC23 (17) Read/Write 4X Registers (p.68-69)
- Request: address; 17; read start Hi, Lo; quantity to read Hi, Lo; write start Hi, Lo; quantity to write Hi, Lo; byte count (for write data); write data (2 bytes per register). Example: read 6 registers from 5 (0x0004), write 3 registers at 16 (0x000F), byte count 06, data FF00 FF00 FF00 (field order reconstructed from figure; the printed figure order is scrambled).
- Response: address; 17; byte count (for read data); read data.
- Description states "can write new contents to a group of 4XXXX registers, and then return the contents of another group" (p.68); i.e. write is performed first, then read. No limit quantities are stated.
- 984-785 only. Broadcast not supported.

### FC24 (18) Read FIFO Queue (p.70-71)
- Request: address; 18; FIFO pointer address Hi, Lo (the 4X register holding the queue count; data registers follow it sequentially).
- Response: address; 18; byte count Hi, Lo (2 bytes; covers queue count bytes plus data register bytes, not the error check); FIFO count Hi, Lo; FIFO data registers (2 bytes each). Example: queue count 3, byte count 0x0008 (reconstructed).
- Up to 32 registers: count plus up to 31 data registers. "If the queue count exceeds 31, an exception response is returned with an error code of 03 (Illegal Data Value)" (p.71). Reads without clearing. 984-785 only. Broadcast not supported.
- The "queue count" is stated as the quantity of data registers (excluding the count register itself).

### Per-controller maximum query/response (App. B, pp.100-105)
Quantities are device limits, not protocol limits. Summary (query = response unless noted), FC01/02 coils-inputs; FC03/04 registers; FC15 coils; FC16 registers:

| Model | FC01/02 | FC03 | FC04 | FC15 | FC16 |
|---|---|---|---|---|---|
| 184/384 | 800 | 100 | 100 | 800 | 100 |
| 484 (8K) | 512 | 254 | 32 | 800 | 60 |
| 584 | 2000 | 125 | 125 | 800 | 100 |
| 884 | 2000 | 125 | 125 | 800 | 100 |
| M84 | 64 | 32 | 4 | 64 | 32 |
| 984 | 2000 | 125 | 125 | 800 | 100 |

FC05/06: 1 coil/1 register. FC07 response 8 coils. FC12 response: 70 data bytes (184/384, 584, 984). FC13/14: 32 data bytes (184/384), 33 (584, 984). FC09/10 (484): 16 data bytes. For FC20/21, "maximum length of the entire message must not exceed 256 bytes" (584, 984). 484 FC03 limit 254 registers is a printed figure that exceeds what fits in 256 bytes (254 x 2 = 508 bytes); it is as printed.
No general maximum frame length is stated except 256 bytes in connection with FC20/21 and "allowable length of Modbus messages: 256 bytes" (p.58).

---

## 4. Diagnostics FC 08 (Ch.3, pp.74-91) and event functions

### 4.1 General (p.74)
- Request: address; 08; sub-function Hi, Lo (2 bytes); data Hi, Lo (2 bytes). The slave echoes function and sub-function in a normal response (p.74). Broadcast not supported.
- Normally 2-byte data field. Exception: sub-function 21 (Modbus Plus statistics) returns 108 bytes (p.86).
- "In general, issuing a diagnostic function to a slave device does not affect the running of the user program in the slave. User logic, like discretes and registers, is not accessed by the diagnostics. Certain functions can optionally reset error counters in the slave" (p.74).
- Support table (p.76): sub-function support per controller. The text conversion is badly scrambled (rows shifted); sub-function names appear on rows that do not match their numbers (e.g. "02 Restart Comm Option", "04 Return Diagnostic Register", "10 Change ASCII Input Delimiter" in the table body, contradicting the detail sections that use 01, 02, 03). Use the detail sections (below) for numbering; use p.76 only qualitatively. Notes: "(1) Clears Counters only".

### 4.2 Sub-function list (decimal, with hex; detail sections pp.77-86)

| Sub (dec/hex) | Name | Query data | Response data | Notes |
|---|---|---|---|---|
| 00 / 0000 | Return Query Data | any | echo query data | Whole response identical to the query (p.77) |
| 01 / 0001 | Restart Communications Option | 0000 or FF00 | echo | see 4.3 |
| 02 / 0002 | Return Diagnostic Register | 0000 | 16-bit diagnostic register | Bit meanings are controller specific (pp.78-80: 184/384, 484, 584/984, 884 tables) |
| 03 / 0003 | Change ASCII Input Delimiter | `CHAR 00` (char in high byte) | echo | CHAR becomes the end-of-message delimiter for future messages, replacing default LF (p.81) |
| 04 / 0004 | Force Listen Only Mode | 0000 | NO RESPONSE | see 4.3 |
| 10 / 000A | Clear Counters and Diagnostic Register | 0000 | echo | see below |
| 11 / 000B | Return Bus Message Count | 0000 | count | |
| 12 / 000C | Return Bus Communication Error Count | 0000 | count | |
| 13 / 000D | Return Bus Exception Error Count | 0000 | count | |
| 14 / 000E | Return Slave Message Count | 0000 | count | |
| 15 / 000F | Return Slave No Response Count | 0000 | count | |
| 16 / 0010 | Return Slave NAK Count | 0000 | count | |
| 17 / 0011 | Return Slave Busy Count | 0000 | count | |
| 18 / 0012 | Return Bus Character Overrun Count | 0000 | count | |
| 19 / 0013 | Return IOP Overrun Count (884) | 0000 | count | 884 specific |
| 20 / 0014 | Clear Overrun Counter and Flag (884) | 0000 | echo | 884 specific; flag is bit 0 of the 884 diagnostic register |
| 21 / 0015 | Get/Clear Modbus Plus Statistics | operation 0003 (get) or 0004 (clear) | get: byte count 006C + 54 words; clear: echo | Modbus Plus specific; no use for generic device |

Sub-functions 05-09 and 22 and up appear as "Reserved" in the (garbled) table (p.76); this is an inference from the garbled listing.

### 4.3 Counter definitions (each text from pp.81-84; "since its last restart, clear counters operation, or power-up")
- Clear Counters and Diagnostic Register (10/0A): "For controllers other than the 584 or 984, clears all counters and the diagnostic register. For the 584 or 984, clears the counters only. Counters are also cleared upon power-up" (p.81). Also resets the comm event counter (p.38).
- Bus Message Count (11/0B): "the quantity of messages that the slave has detected on the communications system". The wording is "detected", not "addressed to this slave" (p.82). Also the "message counter" returned by FC12 (p.40).
- Bus Communication Error Count (12/0C): "the quantity of CRC errors encountered by the slave" (p.82). Only CRC errors are named; LRC and parity error handling is not stated here.
- Bus Exception Error Count (13/0D): "the quantity of Modbus exception responses returned by the slave" (p.82).
- Slave Message Count (14/0E): "the quantity of messages addressed to the slave, or broadcast, that the slave has processed" (p.83).
- Slave No Response Count (15/0F): "messages addressed to the slave for which it returned no response (neither a normal response nor an exception response)" (p.83). Includes the broadcast case in practice, since broadcast gets no response, but the guide does not say it explicitly.
- Slave NAK Count (16/10): messages addressed to the slave for which it returned a NAK (exception 07) response (p.83).
- Slave Busy Count (17/11): messages addressed to the slave for which it returned a Slave Device Busy (exception 06) response (p.84). Exception 05 is not mentioned in any counter definition.
- Bus Character Overrun Count (18/12): messages addressed to the slave "that it could not handle due to a character overrun condition". "A character overrun is caused by data characters arriving at the port faster than they can be stored, or by the loss of a character due to a hardware malfunction" (p.84).
- Counters are 16-bit as returned in the 2-byte data field; the guide does not state wrap or saturation behaviour.

### 4.4 Listen Only Mode and Restart Communications Option (pp.77, 81)
- Force Listen Only Mode (04): "Forces the addressed slave to its Listen Only Mode ... isolates it from the other devices ... No response is returned." When in this mode, "all active communication controls are turned off. The Ready watchdog timer is allowed to expire, locking the controls off. While in this mode, any Modbus messages addressed to the slave or broadcast are monitored, but no actions will be taken and no responses will be sent." "The only function that will be processed after the mode is entered will be the Restart Communications Option function (function code 8, subfunction 1)" (p.81). Used generally "to remove a malfunctioning slave device from the communications system" (p.74).
- Restart Communications Option (01): "The slave's peripheral port is to be initialized and restarted, and all of its communications event counters are to be cleared. If the port is currently in Listen Only Mode, no response is returned. This function is the only one that brings the port out of Listen Only Mode. If the port is not currently in Listen Only Mode, a normal response is returned. This occurs before the restart is executed." On receipt the slave "attempts a restart and executes its power-up confidence tests. Successful completion of the tests will bring the port online." Data FF 00 also clears the Communications Event Log; 00 00 leaves the log as it was (p.77).
- Restart also sets "Continue on Error" or "Stop on Error" mode (p.43; mentioned only there): with Continue on Error the restart event byte (0x00) is appended to the existing log; with Stop on Error the byte is added and "the rest of the log is cleared to zeros." How the mode is chosen by the query is not described in the text (FF00 vs 0000 is described only as log clear/keep). Flagged as ambiguous (section 9).
- Event log records entry into Listen Only (byte 0x04) and restart (byte 0x00) (see 4.6).

### 4.5 FC11 (0B) Fetch Comm Event Counter (pp.38-39)
- Request: address; 0B (no data). Response: address; 0B; status word (2 bytes); event count (2 bytes). (Fixed length response; no byte count field in the Fig.25 example.)
- Status word: FF FF if "a previously-issued program command is still being processed by the slave (a busy condition exists)"; otherwise all zeros (p.39). The program command relates to FC13/14 (section 5).
- Event counter: "incremented once for each successful message completion. It is not incremented for exception responses, poll commands, or fetch event counter commands." Reset by Diagnostics sub 01 (Restart Communications Option) or sub 0A (Clear Counters and Diagnostic Register) (p.38).
- Use: fetch before and after a series of messages to determine whether the slave handled them normally (p.38).
- Example: event count 01 08 = 264 events (Fig.25).

### 4.6 FC12 (0C) Fetch Comm Event Log (pp.40-43)
- Request: address; 0C (no data). Response: address; 0C; byte count; status word (2); event count (2); message count (2); event bytes (0-64 bytes). Byte count = total length of those four fields (6 + number of event bytes). Example: byte count 0C = 6 + 2 event bytes, status 0000, event count 0001, message count 0108 (reconstructed from Fig.27; the text prose says event count 264 (01 08) and message count 289 (01 21), which is inconsistent with the figure values as garbled; do not use the example numbers).
- Status word and event count are identical to FC11. Message counter "contains the quantity of messages processed by the slave since its last restart, clear counters operation, or power-up. This count is identical to that returned by the Diagnostic function (code 08), subfunction Return Bus Message Count (code 11, 0B hex)" (p.40).
- Event bytes: "0-64 bytes, with each byte corresponding to the status of one Modbus send or receive operation for the slave. The events are entered ... in chronological order. Byte 0 is the most recent event. Each new byte flushes the oldest byte" (p.40). App. B: response is 70 data bytes max (6 + 64) for 184/384, 584, 984.
- Event byte types, classified by bit 7 and bit 6 (pp.42-43):
  - Slave Modbus Receive Event: bit 7 = 1. Stored when a query is received, before processing. Bits: 0 not used; 1 Communications Error; 2, 3 not used; 4 Character Overrun; 5 Currently in Listen Only Mode; 6 Broadcast Received; 7 = 1.
  - Slave Modbus Send Event: bit 7 = 0, bit 6 = 1. Stored when the slave finishes processing a query, whether it returned a normal response, an exception response, or no response. Bits: 0 Read Exception Sent (exception codes 1-3); 1 Slave Abort Exception Sent (code 4); 2 Slave Busy Exception Sent (codes 5-6); 3 Slave Program NAK Exception Sent (code 7); 4 Write Timeout Error Occurred; 5 Currently in Listen Only Mode; 6 = 1; 7 = 0.
  - Slave Entered Listen Only Mode: byte value 04 hex (bit 2 = 1, all others 0), "stored by the slave when it enters the Listen Only Mode" (p.43; bit table spans the conversion page break but all bits listed: 0:0, 1:0, 2:1, 3-7:0 — these digits come from the text's one-per-line listing and are consistent with 04 hex).
  - Slave Initiated Communication Restart: byte value 00 hex, stored when the port is restarted by Diagnostics sub 01 (p.43).
- Distinguishing types: bit 7 = 1 is a receive event; bit 7 = 0 and bit 6 = 1 is a send event; bit 7 = 0 and bit 6 = 0 are the two special events (04 listen-only entered, 00 restart).

---

## 5. Exception responses (App. A, pp.94-97)

- Format (p.94): address; function code | 0x80 (MSB set, "exactly 80 hexadecimal higher"); one data byte = exception code; error check. Example: query `0A 01 04A1 0001`, exception response `0A 81 02` (reconstructed from Fig.46, p.95: master 0x0A queries coil 1245 (04A1), the slave returns exception 02).
- "For example, if the slave is a 984-385 with 512 coils, this code would be returned" (p.95).
- Exception codes (p.96-97; the table is scrambled by conversion, meanings paired below from order and wording):

| Code | Name | Meaning (as given) |
|---|---|---|
| 01 | ILLEGAL FUNCTION | "The function code received in the query is not an allowable action for the slave. If a Poll Program Complete command was issued, this code indicates that no program function preceded it." |
| 02 | ILLEGAL DATA ADDRESS | "The data address received in the query is not an allowable address for the slave." |
| 03 | ILLEGAL DATA VALUE | "A value contained in the query data field is not an allowable value for the slave." |
| 04 | SLAVE DEVICE FAILURE | "An unrecoverable error occurred while the slave was attempting to perform the requested action." |
| 05 | ACKNOWLEDGE | "The slave has accepted the request and is processing it, but a long duration of time will be required to do so. This response is returned to prevent a timeout error from occurring in the master. The master can next issue a Poll Program Complete message to determine if processing is completed." |
| 06 | SLAVE DEVICE BUSY | "The slave is engaged in processing a long-duration program command. The master should retransmit the message later when the slave is free." |
| 07 | NEGATIVE ACKNOWLEDGE | "The slave cannot perform the program function received in the query. This code is returned for an unsuccessful programming request using function code 13 or 14 decimal. The master should request diagnostic or error information from the slave." |
| 08 | MEMORY PARITY ERROR | "The slave attempted to read extended memory, but detected a parity error in the memory. The master can retry the request, but service may be required on the slave device." |

The prose-to-code mapping for 01-06 relies on the order of the printed prose blocks matching the order of the name column; the name/prose columns were separated by the conversion (see section 9). The mapping is the natural reading and matches how 05/06 are explained in the program/poll description.

- The ACKNOWLEDGE/BUSY mechanism: tied to the "Program Controller" (FC13) and "Poll Controller" (FC14) functions (and FC09/10 "Program 484"/"Poll 484", FC18 "Program 884/M84", FC19 "Reset Comm. Link"). A program (download/record/verify) command may take long; the slave returns 05 so the master does not time out, then the master polls with a "Poll Program Complete" message. If the slave is still busy with a previous program command it returns 06 for new commands and the master should retransmit later. A poll without a preceding program function yields 01 (Illegal Function). FC11/FC12 status word FF FF flags "program command still being processed" (p.39). Exception 07 (NAK) is returned for an unsuccessful program request via FC13/14. The guide does NOT define the layouts of FC09, 10, 13, 14, 18, 19 or any "Poll Program Complete" encoding, so the mechanism cannot be implemented from this document. For a generic device it is not needed.
- Event-log mapping of exception codes (p.42): 1-3 "Read Exception", 4 "Slave Abort", 5-6 "Slave Busy", 7 "Slave Program NAK".
- Counter mapping: exception count (13/0D) counts all exception responses returned; NAK count (16/10) counts exception 07; busy count (17/11) counts exception 06 (p.83-84).
- No exception codes above 08 are defined in this document (no gateway path/target-failed codes).

---

## 6. LRC and CRC (Ch.1 pp.15-16; App. C pp.110-115)

### 6.1 LRC (ASCII)
- One byte (8-bit binary value), sent as 2 ASCII hex characters. Computed over the message bytes after converting ASCII pairs to binary: add successive 8-bit bytes (address, function, data), discarding carries, then two's complement. Excludes the leading colon and trailing CRLF. Independent of character parity (pp.15, 110).
- Procedure (p.110): (1) sum all bytes into an 8-bit field; (2) subtract the result from FF hex (ones-complement); (3) add 1 (twos-complement).
- Transmission order: "the high-order character will be transmitted first, followed by the low-order character." Example: LRC 61 hex sends `6` then `1` (Fig.47, p.110).
- Reference C code (p.111): `uchLRC = 0; while (len--) uchLRC += *msg++; return (unsigned char)(-((char)uchLRC));`. Operates on the binary message bytes, not the ASCII characters.
- Receiver recomputes and compares; mismatch is an error (no response).

### 6.2 CRC-16 (RTU)
- 16-bit value as two bytes. Computed over all message bytes except the CRC itself (address, function, data); start/stop/parity bits excluded (p.16, p.112).
- Bitwise procedure (p.112-113): (1) load a 16-bit register with FFFF hex; (2) XOR the first message byte with the low-order byte of the register, result in the register; (3) shift register right one bit, zero-fill MSB, examine the LSB shifted out; (4) if LSB was 1, XOR register with polynomial value A001 hex (`1010 0000 0000 0001`); if 0, no XOR; (5) repeat 3-4 until 8 shifts done; (6) repeat 2-5 for each further byte; (7) final register is the CRC; (8) when placed in the message the bytes must be swapped: low-order byte first, then high-order byte. Example CRC 1241 hex sent as `41 12` (Fig.48, p.113).
- Table-driven method (App. C pp.113-115): two 256-entry tables, `auchCRCHi[]` (256 high-byte values) and `auchCRCLo[]` (256 low-byte values), both 256 bytes (512 bytes in total). Loop: `uIndex = uchCRCHi ^ *puchMsg++; uchCRCHi = uchCRCLo ^ auchCRCHi[uIndex]; uchCRCLo = auchCRCLo[uIndex];` with both bytes initialised to 0xFF; returns `(uchCRCHi << 8) | uchCRCLo`. The guide states the function already returns the bytes swapped, so the returned value "can be directly placed into the message for transmission" (p.113); in the printed code that means the "Hi" variable is transmitted first. Apparent confusion: the code's `uchCRCHi` holds the value which, after the swap note, is the byte transmitted first; the text says low-order byte of the true CRC goes first. Both statements are consistent if "returned value" is sent big-endian-style ("Hi" first), but this needs checking when implementing (verify with a known vector).
- Tables are not copied here. The tables are on p.115.
- Table size matters for AVR: 512 bytes of flash vs. a bit-loop of a few instructions (section 8).
- Note: LRC "ladder logic CKSM function" mentions are controller features, irrelevant.
- Slaves count CRC errors only in sub-function 12/0C (p.82). The guide never says what to count for LRC or parity errors.

---

## 7. Differences and additions vs modern spec (observations from this document alone)

Labelled as the extractor's observations. The modern documents were not read here; "differs" means "differs from what this document leads one to expect of common practice and should be checked against Application Protocol V1.1a / Serial Line V1.0 by whoever holds those".

1. Serial timing in this guide is only 3.5 and 1.5 character times with no fixed-time floor for high baud rates (nothing like 1.75 ms / 750 us). No inter-frame/inter-char values for other baud rates.
2. ASCII: terminator is described as CRLF, yet Diagnostics 03 says the default delimiter is "LF" and can be changed. So an ASCII slave has a configurable end-of-frame character. The 584/984 "terminate after LRC with a one-second silence, no CRLF" exception is a legacy behaviour.
3. ASCII character format: this guide states 7 data bits only, with no-parity = 2 stop bits. RTU: 8 data bits, no-parity = 2 stop bits. (Modern practice may prefer even parity default; this guide says no default and gives no recommended default.)
4. Slave address range: states "valid addresses 0-247" and slaves 1-247 (no reserved 248-255 statement).
5. Max registers/coils per function (App. B) are device limits and differ per model: reads 125 regs / 2000 coils on the larger devices (the same numbers appear in modern practice), but FC15 limit is 800 coils and FC16 is 100 registers on the same devices (smaller than the larger limits of the message-size arithmetic). 484 values (254 registers) and 184/384 values (100 / 800) are well off any 256-byte rule. No general "max PDU 253 bytes / ADU 256 bytes" statement exists here; 256 appears only with FC20/21.
6. Diagnostics: this guide lists sub-functions 00-04, 10-21 only (decimal), with 19-21 for 884 / Modbus Plus. Return Bus Communication Error Count is defined as CRC errors only. Bus Message Count counts all messages detected on the bus, Slave Message Count counts addressed/broadcast ones processed; the "No Response" count is separate from busy/NAK counts.
7. Exception codes in this guide stop at 08 (Memory Parity Error); 09, 0A, 0B are not present. 05 ACKNOWLEDGE/06 BUSY/07 NAK are tied to controller program commands (FC13/14 and relatives), not to generic long-running operations. 08 is tied to extended memory read (FC20 context).
8. Write quirks: FC05 states other values than FF00/0000 "are illegal and will not affect the coil" (does not state which exception). FC24 explicitly raises exception 03 when queue count exceeds 31. FC03/04 data are scanned in chunks (a controller property).
9. FC22 formula as printed lacks a NOT on the second And_Mask (likely conversion loss; the example works with the complement, see section 9).
10. Function code list in this guide includes legacy codes (09, 10, 13, 14, 18, 19) with no layout; FC43 (Read Device Identification), FC15-like extras and MEI types do not exist in this guide; FC17 here has fully device-specific response with a fixed "slave ID + run indicator" prefix.
11. Modbus TCP is not present. The only "other network" content is Modbus Plus/MAP where the slave address field is converted to a routing path, the CRC/LRC is not sent, and the rest of the message is the same (p.20) (an early statement of the PDU/ADU idea: the "message" minus address and error check is the PDU), plus one gateway-like remark: the Modbus device address is converted to a node address and routing path by the originating controller/adapter (p.2, p.8, p.20). No gateway behaviour rules (unit identifier forwarding, timeouts, gateway exception codes) are given.
12. This guide says the master "checks each character" for parity as well; the response to a parity error is silent discard (same as CRC/LRC) (p.14, p.94).

---

## 8. Implementation notes for MinModbus (extractor's notes, not from the guide)

- PDU core vs framing: the guide's own Modbus Plus section confirms the split: address and error-check are transport; function + data is the common message. Use it as the argument for one PDU core serving RTU, ASCII and TCP.
- Core function set worth implementing from this guide (generic): 01, 02, 03, 04, 05, 06, 15, 16, plus 07, 08 (sub-functions 00, 01, 02, 04, 10-18 as counters allow), 11, 12, 17, and optionally 22, 23. Skip 09, 10, 13, 14, 18, 19 (undefined here), 20, 21, 24 unless a use arises.
- Counters needed for FC08/11/12 (all 16-bit, RAM): bus message, CRC error, exception, slave message, no response, NAK, busy, character overrun, plus the event counter. That is 9 x 2 = 18 bytes of RAM, plus a diagnostic register (2 bytes) and listen-only flag. An event log (up to 64 bytes) costs up to 64 bytes RAM: make FC12 and the log optional or log-less (return zero event bytes: byte count 6, which the text permits as "0-64 bytes"). Make FC11/12, FC08 counters removable by build flag.
- Listen Only Mode: one bool; in this mode process only FC08/01, send nothing; continue counting. Restart Option: normal response is sent BEFORE the restart; no response if currently in listen only mode.
- Master side (client) implications from the guide: response matching by slave address + function code (normal) or function|0x80 (exception); master must time out and retry on silence (no response is the only signal for CRC/LRC/parity errors, wrong address, and broadcast); after a broadcast write expect no response and wait before the next message; a master issuing FC08/04 gets no response (a timeout is the success case); sub-function 01 in listen-only mode likewise no response. Ensure the master tolerates echo-type responses: FC05, FC06 (echo of query), FC15/16 (address + quantity), FC08 (echo), FC22 (echo), FC21 (echo).
- Master timeout is user configured with no default in the guide; a master needs a configurable timeout. Use the App. B formula `1000 x chars x bits-per-char / baud` to compute frame time (bits per character: RTU 11, ASCII 10, derived from the listed formats). 3.5 RTU characters = 38.5 bit times.
- ASCII mode: timeout between chars up to 1 s (a large receive timeout); accept start `:` anywhere to resync; treat a new colon as the start of a new frame (the guide says devices "monitor the network bus continuously for the colon"). Uppercase output for hex digits is safe since the guide lists A-F; accept lowercase on input cautiously (guide silent). Consider the configurable end delimiter (diag 03) only if cheap: it is a single byte of RAM.
- CRC: a 256x2 byte table is 512 B flash; a nibble table (16x2 bytes) or bit loop is smaller on AVR; the guide's A001 reflected polynomial and 0xFFFF init define the result, so any method can be used and tested against the guide's example `1241` -> bytes `41 12`.
- Quantities: the guide gives no protocol-level maximum, only device limits. Choose limits from the buffer size; return exception 03 when exceeded.
- Write functions FC05 value check: only FF00 and 0000 are valid; anything else is "illegal" (return exception 03; the guide does not specify the exception code).
- Exception 05/06 are not needed for simple devices; a gateway or a slave with long operations could use 06 BUSY (retransmit later) and 05 (accepted, poll for completion); the poll message is not defined here, so a generic use of 05 is not specified by this document.
- A master should handle exception code values 01-08 as defined here and treat unknown codes generically.

---

## 9. Ambiguities and conversion problems

General: the PDF-to-text conversion scrambles the multi-column example tables (field names in one column, example values in another, shifted by one row) and drops some `--` placeholders. Examples marked "(reconstructed)" were derived by matching the narrative text; treat them as likely, not certain. Bytes were not verified against the original PDF.

1. Figure example tables throughout Ch.2 and Ch.3 (Figs.7-8, 10-45): the "Example (Hex)" column is detached from the field-name column and shifted. Figure 8 (response example) in particular has a byte count of 02 / 2B printed against the wrong rows; the text says the message returns 3 registers (6 data bytes), consistent with "Total bytes: 23 ASCII chars / 11 RTU bytes" (1+2+2+2+12+2+2 = 23 for ASCII; 11 for RTU with 6 data bytes).
2. FC function support table p.22-23 and Diagnostic support table p.76: columns collapsed, names misaligned with codes (p.76 shows names such as "Restart Comm Option" next to code 02). Support per model read from these tables is unreliable except where noted.
3. FC22 formula (p.66): the printed formula `(Current AND And_Mask) OR (Or_Mask AND And_Mask)` does not reproduce the printed example result (17 hex); the example and the "And_Mask = 0D" line are consistent with `(Current AND And_Mask) OR (Or_Mask AND NOT And_Mask)` (12 AND F2 = 12; 25 AND 0D = 05; OR = 17). An overbar was probably lost in conversion; cross-check against Application Protocol V1.1a.
4. FC12 example (p.41): text prose says event count 264 (01 08) and message count 289 (01 21), while the figure's byte values (as garbled) read differently. The figure is also mis-assigned (the first row shows "Slave Address CRC)" fragments). Event byte meaning (Event 0 = 20 hex, "Listen Only"; Event 1 = 00, "Restart") is stated, but 20 hex is bit 5 set which is "Currently in Listen Only Mode" in the send/receive event layout, while the dedicated "Entered Listen Only Mode" event byte is defined as 04 hex. The guide's example says "20 hex shows the slave has most recently entered the Listen Only Mode"; that does not match the 04 hex definition. Inconsistency in the source.
5. Exception code table p.96-97: names in the left column and meanings in the right column are interleaved; the order of the prose blocks is used to assign meanings to codes 01-06 (see section 5). Codes 07 and 08 are cleanly aligned.
6. Restart Communications Option / event log: the guide says the restart "places the slave into a 'Continue on Error' or 'Stop on Error' mode" (p.43) but the sub-function 01 section (p.77) only describes the data values FF00 (clear log) and 0000 (keep log). The mapping from data value to Continue/Stop on Error is not stated. The diagnostic register for 184/384 and 484 has bit 0 "Continue on Error" (pp.78-79) which suggests the mode is a flag there, but no rule connects it to the query data.
7. Sub-function 03 data field: written `CHAR 00` (character in high byte, low byte zero), semantic of a missing high/low assignment is inferred.
8. CRC table-driven function: the printed C code has typos from conversion (`*puchMsgg++`, `auchCRCHi[uIndex}`), and the Lo table is declared `static char` (signed) where `unsigned char` is intended. The returned value's byte order relative to the transmitted order is described by the guide as already swapped (see 6.2); verify with a test vector.
9. App. B numeric tables are model-specific; the 484 figures (e.g. 254 holding registers per query) are as printed and not consistent with a 256-byte message. The guide's model of "limits" is per-controller, not a protocol rule.
10. Ch.1 p.10 says valid function codes are "1 - 255", while p.94 says valid codes are below 80 hex (so that the exception MSB is distinguishable). Inconsistent as stated; the p.94 rule is the operative one.
11. Timing: "0.3 ms for each 8 bits of data to be returned" for CRC time (p.107) and the 5 ms J478 modem figure are device-specific and carry no protocol meaning.
12. FC17 Micro 84: byte count 8 but only 5 bytes listed (p.56); 884 table layout scrambled by conversion (p.57).
13. The guide has no description for FC 09, 10, 13, 14, 18, 19 although they appear in tables and in the exception-code descriptions ("Poll Program Complete" command is mentioned only in the exception table).
14. Modbus Plus statistics (FC08/21, pp.86-91): 54 words; the table is reproduced garbled (words 18-34 rows misaligned). Not extracted; irrelevant to this library.
15. LRC example "61 hex" sends the characters `6` and `1`; consistent with hex digits in upper-case in the figure but case is not stated explicitly.
16. Printed page numbers are used for citations; where the text conversion merges pages, section titles are still given in the heading of each row for lookup.
