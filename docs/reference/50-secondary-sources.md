# Secondary Modbus sources: practical notes for MinModbus

These are our notes on three documents: "Modbus for Field Technicians", published by Chipkin Automation Systems; the Modicon "Modbus Protocol" guide; and the Object Messaging Specification for Modbus/TCP, published by Modbus-IDA. They belong to their publishers and are not included in this repository. Short passages are quoted and marked as quotations; everything else is in our own words.

Scope: three secondary documents from `.work/standards/text/`. The normative specs are covered by other reference files. Every fact below comes from the texts. Where I could not confirm something from the text, I say so. Nothing is filled in from memory.

Citation keys:
- **[A]** `MODBUS_2010Nov12.txt`: "Modbus for Field Technicians" (Chipkin, 2010). Cited by section number (§) and the booklet's own page number from its table of contents.
- **[B]** `modbus_protocol.txt`: 2000 PDF capture of the Modicon "Modbus Protocol" guide. Cited by chapter and section (B has no usable printed page numbers in the capture).
- **[C]** `Object_Messaging_Protocol_ExtensionsVers1.1.txt`: Object Messaging Specification for Modbus/TCP, V1.1 (Modbus-IDA, 2004). Cited by section, table or appendix.

## Source quality (read before relying on any of this)

- All three captures contain damaged characters (the "�" in the extract stands for bytes that were not valid UTF-8, for example the copyright sign in [C] and the mark after "Datalene" in [A] §16). The text content is readable, but do not copy a character from these files without checking the PDF.
- **[B] is truncated in places.** §1.3.1 ends mid-sentence ("...Wh"). §4.2 (exception code table) has a heading and no table. §5.1 (maximum query/response parameters per controller) is empty: the listing is an image that the capture did not keep. §3.2.4 (diagnostic register bit layout), §2.2.8/2.2.9 (event byte layouts), §2.2 (the supported-by-model Y/N table) and the §2.2.12 slave-ID tables are also empty. **The exception code list in [B] is therefore missing; use [A] §9 for codes 1 to 6.**
- **[C] is truncated** at Appendix A "Channel Assignment and Release": the text ends at "The server will maintain a 'guard band'". Its header says "Version 1.1" while the body heading says "Version 1.0".
- Tables in [A] §20 and §21 lost their column alignment in extraction. Where I quote them below, I say which part is unclear.

---

## 1. From [A]: practical interoperability issues

For each point: what the booklet says, then what it recommends.

### 1.1 Addressing: "40001" versus PDU address 0 (§2, §3, p.8-11)

- The four data areas are named by a leading digit plus a 4-digit point number: 0xxxx coils, 1xxxx inputs, 3xxxx input registers, 4xxxx holding registers (§1, p.6-7). The digit is not sent on the wire; it is implied by the function code.
- The message carries an **offset from zero**. Holding register 40001 is sent as 0000; the "public" number 40108 is sent as 006B hex = 107 (§3, p.9-10). Example: reading 40108-40110 from device 17 sends `03 00 6B 00 03`.
- Six-digit addressing (400001, 400002, ...) exists only because 5-digit numbering runs out after 9999 points per type (§2, §3). The booklet says the protocol itself allows point numbers up to 65535 (§2, p.8).
- Some vendors number points from 1 and do not use the 0xxxx...4xxxx prefixes. The booklet's advice is to assume point 1 = 40001 and check it (§3, p.11).
- **Recommendation in [A]:** configure the client with the public number, and check the offset in a capture (§3). The booklet does not give a separate rule for the off-by-one; it states the zero-based wire address and leaves the rest to the vendor docs.

### 1.2 Data types: 16-bit only (§4, §5, §6, p.12-15)

- Registers are 16-bit unsigned whole numbers (0 to 65535). The booklet says "only whole numbers are permitted" (§4).
- Three conventions carry larger values in two consecutive registers, and the protocol does not mark which is used: **long integer** (32 bit), **MK10** (first word = units, second = count of 10 000s), and **IEEE 754 floating point** (§4, p.12-13). The booklet says that only the vendor docs identify which one applies.
- The booklet says both sides must use the same floating point scheme, and that some servers and clients do not support floats at all (§5, p.13).
- **Recommendation in [A]:** read the vendor docs for each point (§4). Support is convention-based; neither side can detect it from the bytes.

### 1.3 Scaling (§4, p.12)

- Vendors send scaled integers and document the multiplier. Example: 58.5 is sent as 585 with a note "scale by 10" (§4).
- The booklet says scaling "is achieved by adopting a convention between the client and the server" (§4).
- **Recommendation in [A]:** document the scale per point in the vendor table, and check it when a value looks 10x or 100x off (§20, Practical Tip).

### 1.4 32-bit integers and floats across two registers: word and byte order (§6, §20, §21, p.14-15, 66-75)

- The four orderings of the 4 bytes in two words are described in §6 and §21 (the §21 table in the capture is garbled; see below). Byte order inside a word and word order across the pair can both differ between devices (§6).
- The booklet states the Modbus spec is big-endian and quotes the Modbus Application Protocol Specification V1.1b: "Modbus uses a 'big-Endian' representation for addresses and data items. This means that when a numerical quantity larger than a single byte is transmitted, the most significant byte is sent first." (§21, p.71). It then says the IEEE 754 standard does not define byte order of the payload, so the **byte order of the float is a convention between the two devices** (§21, p.69-71).
- Worked example, value 123456.00 (single precision, IEEE bytes 47 F1 20 00). The booklet's table (§21, p.74) prints four register pairs that all decode to 123456.00: `0x2000 0x47F1` (plain move), `0xF147 0x0020` (byte and word swap), `0x0020 0xF147` (byte swap), `0x47F1 0x2000` (word swap). Which keyword produces which pair is the unclear part (see below).
- Practical test from the booklet: request a known float; if the value is impossible (for example a double-digit exponent), the order is probably wrong (§21, p.72).
- **Unclear in [A]:** the "Swap Mode" column in the §21 function tables (2.i16-1.float / -s / -sb / -sw) does not line up with the byte patterns in the example rows after extraction. The §20 example (`1` and `2` giving 131073 / 16777728 / 65538 / 33554688) also has one value with no label. **Do not take the mapping from keyword to swap mode from this text. Check the PDF (or a test device) before writing the table.**
- The booklet's own advice: test all orders against a known value, and set "byte order" on both ends when the device allows it (§6, §21).

### 1.5 Bit order (§7, p.16)

- Old Modicon PLCs numbered bits 1 to 16; modern systems use 0 to 15 (§7).
- In [B] §2.2.1, coil/input bits are packed LSB first in each byte; the first coil is bit 0 of the first byte (in [B] §2.2.1).
- **Recommendation in [A]:** check the vendor's bit numbering against the bit order in the frame.

### 1.6 Gateways and stale data (§8, p.17)

- Modbus has no "data valid" flag. Gateways in each direction have two options when the back-end link is down: serve the last value (with no way to say it is old), or **do not respond** and let the client time out.
- The booklet names the second option as the strategy of the FieldServer gateway (§8).
- **Recommendation in [A]:** the booklet does not recommend one option. It describes the timeout approach as FieldServer's choice. Pick one policy and document it.

### 1.7 Exceptions (§9, p.18-19)

- Exception response: the function code's MSB is set (function + 0x80), and the data field holds one exception code (§9; [B] §4.1 for the same rule). Example in [B] §4.1: a read of a nonexistent coil from slave 0A returns `0A 81 02` (exception 2). The [A] §9 byte listing is garbled in the capture; use [B] for the example.
- Codes listed in [A] §9:
  - 1 ILLEGAL FUNCTION: function not allowed by the slave.
  - 2 ILLEGAL DATA ADDRESS: address not allowed.
  - 3 ILLEGAL DATA VALUE: value in the query not allowed.
  - 4 SLAVE DEVICE FAILURE: unrecoverable error while acting on the query.
  - 5 ACKNOWLEDGE: request accepted, takes a long time; the master can poll later to check completion. The booklet names a "Poll Program Complete" command, which belongs to old PLCs.
  - 6 SLAVE DEVICE BUSY: retry later.
- **Recommendation in [A]:** the master should treat 5 and 6 differently from 1 to 4 (retry or wait; do not give up), and the slave should use exception 2 for a missing point.

### 1.8 Timeouts and no response (§4.1 in [B], §9, §10, §19, §18 tips, p.20, 64)

- Four outcomes of a query: normal response; no response because the query was not received; no response because the query had a comm error (parity, LRC, CRC); exception response. The two no-response cases both appear to the master as a timeout ([B] §4.1).
- [A] §19: no response is called a **timeout**. Causes named: wrong IP address or baud rate, wrong device number, points that do not exist.
- [A] §16 Tip #8 (p.37-38): some devices take up to 1 s between a request and a reply; some can only be polled once every x s. The booklet gives no general master timeout value.
- [A] §10: a master must wait long enough for a response before the next poll, or the responses can overlap.

### 1.9 One master per serial trunk; several clients (§10, §11, p.20-27)

- Serial Modbus is poll-response with one master. Over Ethernet several masters can poll a server, but the number of simultaneous connections a device can handle is rarely published (§10, p.20).
- RS232 carries two devices per segment, so a second client is not possible. On RS485 a second client "will cause errors" because it does not know about the other's polls (§11, p.21).
- The booklet's answer is a gateway with port expansion and a cache (§11).
- **Recommendation for MinModbus:** a serial endpoint is single-master. A TCP endpoint must say how many sockets it accepts.

### 1.10 Old and slow devices (§12, p.27)

- Common limits: one data point per message (length 1), and a delay between messages (§12).
- **Recommendation in [A]:** the master needs a configurable inter-request delay per device.

### 1.11 Variants: ASCII, JBUS, Enron (§13, p.27)

- RTU and ASCII are not interoperable: "A Modbus RTU master cannot read a Modbus ASCII field device" (§13).
- ASCII doubles the length of a message (§13).
- JBUS: an RTU variant allowing more than 9999 points per type (§13).
- Enron: conventions that put multi-word data objects in the messages; both sides must support them (§13).

### 1.12 Physical layer: RS232, RS485, TCP (§14-§16, p.30-44)

- RS232: one master and one slave; about three conductors (Rx, Tx, ground); a few hundred feet (§14, §15).
- **Handshaking:** if a device waits for hardware handshaking signals, it never answers. The booklet's fix is to jumper DCD(1)/DTR(4)/DSR(6) together and RTS(7)/CTS(8)/RI(9) together on the device side (§15, p.31).
- RS485: up to 128 devices per the standard, but "take care" beyond 32; each device a unique address; same baud, data bits, stop bits and parity on all (§14).
- RS485 tips (§16):
  - Use **three** wires; the third is a signal reference, not a ground connection (Tip #1).
  - Connection order and isolation matter when powered devices are connected (Tip #2).
  - Cable: a cable with a nominal impedance (for example 100 ohm) rather than an impedance per length; Belden 3106A / 3107A named; Cat5 can be used with one pair for Tx/Rx and one conductor from another pair for the reference (Tip #5).
  - Devices per trunk: use the unit load (UL) on the data sheets, not the nominal 32 (Tip #6).
  - Length: up to 4000 ft at up to 76800 baud, shorter at higher rates (about 2500 ft at 115k) (Tip #7). The text reads "38k400 over 76k800" (almost certainly 38400 over 76800; the characters are damaged).
  - Reflections: terminating resistors at each end of a linear trunk, between Tx and Rx; some devices have one built in that must be disabled unless the device is at an end (Tip #9).
  - Biasing: each device has pull-up/down resistors; add devices and they can stop working (Tip #9).
  - Avoid star wiring (Tip #10).
- TCP/IP: all devices are peers; one device can be both master and server (§14).
- Tip #8 (bandwidth, §16, p.37-38):
  - One message reads consecutive points of **one type only**. Reading 40001 and 40003 needs `length=3` (one message) or two messages.
  - **A single message cannot read more than 125 16-bit words.** Some devices have lower limits (the booklet gives 8 for one device).
  - Estimate: characters per second ~ baud / 10; words per second ~ that / 2. The booklet's example: reading 125 registers at 19200 baud takes about 0.15 to 0.35 s with typical latencies (includes client and server latency).

### 1.13 Troubleshooting and tools (§17-§22, p.46-77)

- Kit listed in §17: USB-to-RS485 converter, USB-to-RS232 converter, laptop, Wireshark, a scanner tool, a parser tool, break-out box, DB9 and DB25 adapters, an Rx/Tx crossover module, terminating resistors (52.3, 75, 100, 120, 150 ohm, 0.25 W, §17 item 11), and a hub.
- TCP capture (§18, §22):
  - Use a **hub** (or a switch with a monitor port or learning mode turned off), or the capture will miss traffic.
  - Mixed 10 and 100 Mbit links: not all hubs copy messages between the two speeds, so frames can be missed (Gotcha #2).
  - Display filter `mbtcp`; a Modbus device ID filter `modbus_tcp.unit_id == 11`; standard port `port 502` ("assumes every device is compliant") (§18).
- Scanner tests (§19): a request is run once or auto-repeated; no answer means timeout; floats and 32-bit values shown from two registers may look wrong because of byte or word order (§19, p.65).

---

## 2. From [B]: what is useful to an implementer

### 2.1 Chapter 1: framing and transmission modes

- Master-slave: only the master starts a transaction; slaves answer only messages addressed to them; **broadcast gets no response** (§1.1.1). Standard function codes do not support broadcast for reads (for example §2.2.1 "Broadcast is not supported").
- ASCII (§1.2.1): each byte is two ASCII hex characters; 7 data bits, LSB first; parity optional (1 stop bit with parity, 2 without); message starts with `:` and ends with CR LF; error check is LRC; **inter-character gaps of up to one second are allowed**.
- RTU (§1.2.2): 8 data bits per byte, binary on the wire; CRC error check; "each message must be transmitted in a continuous stream". [B] does not give the RTU inter-frame silence time. I could not confirm it from the text.
- The mode and serial parameters must match on all devices on a network (§1.2).
- On Modbus Plus/MAP the Modbus CRC is not sent because the network checks it (§2.1.3). This is the only place [B] discusses a transport without a CRC or LRC.

### 2.2 Chapter 2: function codes and details

Function codes listed in [B] (the "Y/N" support table is missing from the capture):

| Code | Name (as in [B]) | Note in [B] |
|---|---|---|
| 01 | Read Coil Status | no broadcast |
| 02 | Read Input Status | no broadcast |
| 03 | Read Holding Registers | no broadcast; 2 bytes per register, high byte first |
| 04 | Read Input Registers | no broadcast |
| 05 | Force Single Coil | FF00 = ON, 0000 = OFF; any other value is illegal and "will not affect the coil" (no exception code named) |
| 06 | Preset Single Register | 16-bit value (10-bit on M84/484) |
| 07 | Read Exception Status | 8 coils in one byte |
| 08 | Diagnostics | Chapter 3 |
| 11 | Fetch Comm Event Counter | Counter +1 per successful completion; not for exception responses, poll commands, or this function |
| 12 | Fetch Comm Event Log | Up to 64 event bytes, byte 0 the newest |
| 15 | Force Multiple Coils | unused bits zero-filled |
| 16 | Preset Multiple Registers | 16-bit values; 10-bit on M84/484 |
| 17 | Report Slave ID | content is device-specific |
| 20 | Read General Reference | 984 extended memory; 256-byte limit (§2.2.13) |
| 21 | Write General Reference | as 20 |
| 22 | Mask Write 4x Register | 984-785 only; see the formula note below |
| 23 | Read/Write 4x Registers | 984-785 only |
| 24 | Read FIFO Queue | 984-785 only; count up to 31 data registers; count >31 gives exception 03 |

Details that matter for an implementer:

- **Data addressing:** zero-based, as in [A] §3 (§2.1.1).
- **Byte count** excludes itself and the check field; in ASCII it counts binary bytes, not characters (§2.1.2).
- **Exception response:** the function code with MSB set; the data holds the exception code. Example in [B] §4.1: slave 0A, read coil at 04A1 with count 1 gives exception 02 on a device without that coil.
- **Diagnostics (FC 08)** (§3): the subfunction is a 2-byte field, and the slave echoes the function and subfunction. Diagnostics do not change the user program. Subfunctions listed in §3.2:
  - 00 Return Query Data (loopback)
  - 01 Restart Communications Option (clears counters; FF00 also clears the event log; the only way out of Listen Only mode)
  - 02 Return Diagnostic Register (bit table missing from capture)
  - 03 Change ASCII Input Delimiter (replaces LF)
  - 04 Force Listen Only Mode (no response is sent; the device stops taking actions until restarted)
  - 10 Clear counters and diagnostic register (counters only on 584/984)
  - 11 Return Bus Message Count
  - 12 Return Bus Communication Error Count (CRC errors)
  - 13 Return Bus Exception Error Count
  - 14 Return Slave Message Count
  - 15 Return Slave No Response Count
  - 16 Return Slave NAK Count
  - 17 Return Slave Busy Count
  - 18 Return Bus Character Overrun Count
  - 19 and 20 are 884-specific
  - 21 (0x15) Get/Clear Modbus Plus statistics (Modbus Plus specific)
- **Counters (FC 11, FC 08 subfunctions):** these are useful to a server; [B] §2.2.8 gives the rule for FC 11, and §3.2 defines the others.
- **Mask Write (FC 22), formula is unclear:** [B] §2.2.15 prints `Result = (Current Contents AND And_Mask) OR (Or_Mask AND And_Mask)`. Its own notes say that with `Or_Mask = 0` the result is `Current AND And_Mask` (which the printed formula gives), and with `And_Mask = 0` the result is `Or_Mask` (which the printed formula does **not** give: it gives 0). The printed formula is therefore inconsistent with its notes; the second term probably should be `Or_Mask AND NOT And_Mask`. **I cannot resolve this from the text. Check the Application Protocol spec before implementing FC 22.**
- **FIFO (FC 24):** the queue count register comes first in the response; the function does not clear the queue (§2.2.17).

### 2.3 Chapter 4 and 5: exceptions and application notes

- **Exception codes:** §4.2 has no table in the capture. Use [A] §9.
- **Maximum parameters (§5.1):** the per-controller limits are an image that was not captured. [B] does not provide them as text.
- **Serving rule for large requests (§5.2 note D):** a slave can receive more data than it can process in one service period; it buffers the request and completes it at the end of later scans.
- **Timing model (§5.2):**
  - Transmission time: `Time (ms) = 1000 * (character count) * (bits/character) / baud rate` (the formula is printed as "1000 * (character count) * (bits/character)" and then "Baud Rate"; the division is implied).
  - The slave answers at the end of its controller scan: worst case one full scan, average half a scan.
  - Per-model service time at the Modbus port: 484 about 1.5 ms; 584 and 984 about 1.5 ms per port; 184/384 from 0.5 ms (small data) up to about 6.0 ms for 100 registers or 7.0 ms for 800 coils.
  - LRC calculation: under 1 ms. CRC: "about 0.3 ms for each eight bits of data to be returned in the response" (the wording is unclear; it probably means per byte. Do not rely on the figure).
  - Modem timing: RTS/CTS pins jumpered means negligible delay; J478 modems about 5 ms.
- **Notes for 584 and 984A/B/X (§5.3):**
  - Ports 1 and 2 together: maximum combined baud rate 19 200.
  - **Port lockup:** ASCII messages with zero data length or no device address (for example `:` CR LF) can lock the port. Reject them.
  - ASCII may end after the LRC without CR LF, if an interval of at least 1 s follows the LRC (§5.3, "Terminating ASCII Messages").
- **Master timeout guidance:** [B] gives **no master timeout value**. The only timing rules are the ones above. [A] §16 Tip #8 gives device latencies of up to 1 s and a typical 0.15 to 0.35 s for a 125-register read. [C] Appendix A uses 1 s as the server's inactivity limit for its own tunnel.

### 2.4 Chapter 6: LRC and CRC

- **LRC (ASCII) §6.1:** add all bytes (excluding the leading colon and trailing CR LF) into an 8-bit field, discarding carries; take the one's complement (subtract from FF); add 1. The LRC is sent as two ASCII characters, high digit first.
  - **Unclear:** the text says "add all bytes in the message, excluding the starting colon and ending CRLF". It does not say whether that means the decoded binary bytes or the ASCII characters. The C example takes a binary buffer, which suggests decoded bytes. The C listing is also damaged (`char_uchLRC`), so the code cannot be copied as printed.
- **CRC (RTU) §6.2:** start with FFFF; XOR each byte into the low byte; shift right, zero-filling the MSB; if the LSB shifted out was 1, XOR with A001 hex; repeat for 8 shifts per byte. Only the 8 data bits of each byte take part (start, stop and parity do not).
  - The text says the low-order byte is sent first (Figure 9 is an image).
  - The table-driven C listing returns `(uchCRCHi << 8) | uchCRCLo` with the bytes "already swapped", and says that value can go directly into the message. Combined with the "low byte first" rule, the value's low byte is sent first. The text does not state this directly, and the listing has typos (`puchMsgg`, `auchCRCHi[uIndex}`). **Verify with a test frame from a known device before coding.**
  - [B] does not give a test vector.

---

## 3. From [C]: the Object Messaging extension (short)

**What it is.** A 2004 Modbus-IDA specification for carrying object-oriented messages (class, instance, service) over Modbus/TCP. It is an extension, not a change to the base protocol. Its own text says object-incapable devices answer an unknown function with exception 01 ILLEGAL FUNCTION (Compatibility section).

**Function code.** Object messaging uses **function code 91 (decimal), 0x5B**, "wherever possible" (Data Transmission). Object-incapable servers reply with exception 01 (`DB 01` for 0x5B). Appendix A adds a fallback that tunnels messages through FC 03 (read registers) and FC 16 (write registers), for devices that cannot add a new function code.

**Message format (Message Structure, Tables 1 and 2):**

- Fragment Byte Count (1 byte): length of the messaging portion after itself; maximum 197.
- Fragment Protocol (1 byte): bit 0 "fragment in process"; bit 1 "last fragment"; bits 2-4 reserved; bits 5-7 sequence number (rolls 0-7).
- Class ID (16 bits), Instance ID (16 bits; 0 means the class), Service Code (16 bits), Data (N x 16 bits), optional stuff byte to reach a word boundary.
- Requests and notifications have odd service codes; the response is request + 1 (Table 2). The first parameter of every response is a 16-bit error code (Appendix B): 0 success; 1-127 general (1 invalid service code, 2 invalid parameter, 3 invalid attribute, 4 out of range, 5 not valid in this state, 6 fragmentation error, 7 fragments from multiple messages, 255 unspecified); 128-255 device-type specific; 256-65535 manufacturer specific.
- **Unclear:** the Data Transmission section says requests have **even** codes and responses **odd**. Table 2 and the Appendix A examples use odd for requests (`00 07` request, `00 08` response). I went with Table 2 and the examples.
- **Unclear:** the 197-byte limit is described in two ways (fragments "less than or equal to 197" including the count byte; and "195 or less" payload per fragment). The difference is not explained.

**Object model.** Classes, instances, attributes, services (request/response and notify). "Notify" services need an application-level acknowledge (Data Transmission).

**Addressing.** Each node has an IP address and a Unit ID, 0-247. Unit ID 255 is "generally" the gateway itself. A client should use Unit ID 0 when the IP address has exactly one device (Network Access and Addressing).

**Tunnel (Appendix A).** Uses FC 03 and FC 16 with a signature block (`SE` `MI` plus a checksum word, `0x5F72`), a channel mailbox and assignment table, and per-channel request and response buffers of 100 registers each. The client bids for a channel by writing to the mailbox and checks the assignment. The server closes a channel after 1 s without a new request; a client that releases voluntarily writes 0 to its assignment word. Discovery reads the whole register space in 125-word blocks (about 80 reads for 10 000 words, per the text).

**Relevance to a small Arduino library.**

- **Low priority.** The base library does not need object messaging. The only part with a cheap cost is answering FC 91 with exception 01, which the default "unknown function" path already does.
- **Costly.** The tunnel needs two buffers of about 100 registers per channel (about 200 bytes each, the text's own sizes). Derived from the text: about 400 bytes of RAM per channel plus the assignment table, and up to 40 channels. That is far beyond a small AVR. Any support would need its own build flag and a stated RAM cost (CLAUDE.md design rule).
- **Relevant pieces for TCP:** Unit ID handling (0-247, 255 for a gateway) and the "exception 01 for unknown function" rule are relevant to a TCP server and gateway even without object messaging.

---

## 4. Notes for MinModbus (my own notes, not from the sources)

These are proposals for the owner to decide. Each should be recorded in `docs/DECISIONS.md` if chosen.

1. **Addressing.** The register table in flash uses the zero-based wire address. Document the `4xxxx` mapping (public number minus 40001, plus a note on 6-digit form) in the user docs. A helper that converts a public number to a PDU address costs flash for the conversion code only. Measure before adding it.
2. **Multi-word values.** Helpers for 32-bit integers and IEEE 754 floats across two registers are the most common field problem ([A] §1.4, §19, §20, §21). Options for the owner:
   - a word-order (and byte-order) parameter per table entry, selected at build time or in the entry (flash cost per entry; measure);
   - a documented recipe only, with no helper.
   The library should not guess; the docs should show a test to find the order (a known value, [A] §21).
3. **Scaling.** Scale factors belong in the vendor's table, not in the library. If the table format carries a scale, state its flash cost.
4. **Exceptions.** Use exception 2 for missing points, 3 for bad values, 1 for unknown functions. Document exceptions 5 and 6 for the master side (retry or wait, [A] §9).
5. **Broadcast.** Serve broadcast writes without sending a response; reject broadcast reads ([B] §1.1.1, §2.2). [B] does not say which address is the broadcast address; check the normative spec.
6. **FC 08 counters.** If diagnostics are supported, implement a small subset first (loopback, counters). Each counter is a RAM cost; list them in the flash/RAM budget.
7. **Mask Write (FC 22).** Do not implement until the formula is checked against the Application Protocol spec (§2.2, unclear formula above).
8. **Limits.** Document: max 125 registers read, max 100 written (the text in [C] gives 100 for FC 16). Check the FC 16 figure against the normative spec.
9. **Master requests.** Batch only contiguous points of one type, up to 125 words ([A] §16 Tip #8). Add an inter-request delay setting for slow devices ([A] §12) and a per-request timeout. The booklet gives no default timeout; the owner must choose one and test it on hardware.
10. **Timeouts and ASCII.** Document the 1 s inter-character limit for ASCII ([B] §1.2.1) and the 1 s terminator rule ([B] §5.3). Reject zero-length or addressless ASCII frames, which can lock some devices ([B] §5.3).
11. **Single master on serial.** The serial endpoint serves one master. A TCP endpoint must state its connection limit ([A] §10).
12. **Gateway policy.** A gateway needs a written stale-data rule: serve the old value, or stop responding. [A] §8 gives both options and the timeout route.
13. **RS485 docs.** Put the three-wire, termination and biasing advice ([A] §16) in the user docs, not the library code.
14. **Verify before coding.** The points marked "unclear" above (the §21 swap-mode table, FC 22 formula, the CRC byte order, the LRC input bytes, and the FC 91 even/odd rule) must be checked against the normative specs or a test device.

## 5. Not checked

- I did not compare [B] with PI-MBUS-300 (another person covers that guide). [C] cites PI-MBUS-300 Rev. E (March 1993) as its reference [1]; [B] does not name a PI number or revision. The title matches, so [B] is probably the same guide, but I did not check the content line by line. The parts of [B] I would check first against PI-MBUS-300 are the Application Notes (timing, ch. 5) and the LRC/CRC chapter (ch. 6), because those look most like extra material.
- I did not check any figure or image in the three sources; the captures have no figure content.
- The Modbus Application Protocol and Serial over Line specifications are not covered here.
