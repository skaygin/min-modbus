# Modbus over Serial Line V1.0 - implementer's reference for MinModbus

These are our notes on the MODBUS over Serial Line specification, published by the Modbus Organization (modbus.org). It belongs to its publisher and is not included in this repository. Short passages are quoted and marked as quotations; everything else is in our own words.

Source: `.work/standards/text/Modbus_over_serial_line_V1.txt` ("MODBUS over serial line specification and implementation guide V1.0", modbus.org, 12/02/02, 44 pages). All section numbers below are the source's own. Part 8 is the only part that is not from the source. Source line numbers are given as `L<n>` where useful for checking.

Normative words follow source section 1.3: MUST/REQUIRED = mandatory; SHOULD/RECOMMENDED = desired, may be ignored with understanding of the implications; MAY/OPTIONAL = truly optional. The source says these words are underlined in the original, but the underlining is lost in the text conversion, so the strength of a sentence is taken from its wording only. Lower-case "must/should" in the source is quoted as written.
Compliance (1.4): not conformant if any MUST of its implementation class is not met; all MUST + all SHOULD = "unconditionally compliant"; all MUST but not all SHOULD = "conditionally compliant".

---

## 1. Layers and the serial ADU

- (1.2) Serial Line protocol is Master-Slave, at OSI level 2 (data link); the Modbus application protocol is level 7. On serial line the client role is the Master, the slaves are servers.
- (2.3) The PDU (function code + data) is independent of the underlying layer. The serial ADU is: **Address (1 byte) | Function code (1 byte) | Data | Error check (CRC or LRC)**. The sender builds the PDU, then adds the fields.
- (2.3) The Address field holds only the slave address. A master addresses a slave by putting its address in the request; the slave puts its own address in its response.
- (2.3) The error check is a "Redundancy Checking" computed over the message contents; the method depends on the mode (CRC-16 for RTU, LRC for ASCII).

### Address space (2.1, 2.2)

| Address | Meaning |
|---|---|
| 0 | Broadcast. "All slave nodes must recognise the broadcast address" (2.2). |
| 1..247 | Individual slave addresses; each must be unique on the bus (2.1, 2.2). |
| 248..255 | Reserved. |

- The master has no address (2.2). At most 247 slaves on a bus (2.1). Only one master at a time on the bus (2.1).
- (2.3) says "valid slave nodes addresses are in the range of 0 - 247 decimal" (0 included because of broadcast); individual devices get 1-247.

### Maximum sizes

| Mode | Limit | Source |
|---|---|---|
| RTU frame | 256 bytes = 1 addr + 1 func + 0..252 data + 2 CRC | 2.5.1, Fig 12 and the sentence "The maximum size of a MODBUS RTU frame is 256 bytes" |
| ASCII frame | 513 characters = ':' (1) + addr (2) + func (2) + data (0..2x252 = 504) + LRC (2) + CR LF (2) | 2.5.2.1, Fig 17 and the remark "the maximum size of a MODBUS ASCII frame is 513 characters" |

The data field is thus max 252 bytes in both modes (the 253-byte PDU maximum is derived arithmetic, not stated in this document).

---

## 2. Master/slave principle and state diagrams

### 2.1 Principle
- Communication is always initiated by the master. Slaves never transmit without a request and never talk to each other. The master initiates only one transaction at a time.
- **Unicast**: master addresses one slave (1-247); the slave processes and returns a reply. A transaction = 2 messages.
- **Broadcast**: master sends to address 0. **No response is returned** to broadcast requests. "The broadcast requests are necessarily writing commands. All devices must accept the broadcast for writing function." (2.1). This document does not list which function codes qualify; it only says "writing". (The counter diagram, 6.1.2, has a decision "function code prohibited in broadcasts", so some function codes are prohibited in broadcast. The list is in the Application Protocol spec.)

### 2.4.1 Master state diagram (Fig 7; the figure text is garbled, the table is rebuilt from the figure fragments plus the explanation text)

States: **Idle** (initial after power-up), **Waiting for reply**, **Waiting turnaround delay**, **Processing reply**, **Processing error**.

| From | Trigger / guard | Action | To |
|---|---|---|---|
| Idle | request sent to a slave (unicast) | response time-out is started | Waiting for reply |
| Idle | request sent in broadcast mode | turnaround delay is started | Waiting turnaround delay |
| Waiting turnaround delay | turnaround delay expiration | - | Idle |
| Waiting for reply | reply reception [expected slave] | response time-out is stopped | Processing reply |
| Waiting for reply | reply reception [unexpected slave] | response time-out keeps running (text) | Waiting for reply |
| Waiting for reply | response time-out expiration | an error is generated | Idle (retry possible) |
| Processing reply | frame error | - | Processing error |
| Processing reply | end of reply processing | - | Idle |
| Processing error | end of error processing | - | Idle |

Notes from 2.4.1 text:
- A request can only be sent in Idle. After sending, the master leaves Idle and cannot send a second request.
- The Response time-out is "application dependant" and prevents staying indefinitely in Waiting for reply.
- On reply receipt the master checks the reply before processing it. Failures: reply from an unexpected slave (time-out kept running), or "an error in the received frame" (a retry may be performed).
- On time-out: error, back to Idle "enabling a retry of the request". The maximum number of retries depends on the master set-up.
- Broadcast: no reply, but a Turnaround delay is respected so slaves can process the request before the next one is sent.
- In unicast the Response time-out must be long enough for any slave to process the request and send its response. In broadcast the Turnaround delay only has to cover processing the request and being ready for the next one. So the Turnaround delay "should be shorter than the Response time-out."
- **Typical values (text, not requirements): Response time-out 1 s to several seconds at 9600 bps; Turnaround delay 100 ms to 200 ms.**
- Frame error = (1) parity checking on each character; (2) redundancy check (CRC/LRC) on the whole frame (see 2.6).
- The diagram is "intentionally very simple": it ignores line access, framing, retry after transmission error.
- The text says nothing about what "Processing error" does beyond "a retry may be performed"; retry policy is ours.

### 2.4.2 Slave state diagram (Fig 8; garbled, reconstructed)

States: **Idle** (initial after power-up), **Checking request**, **Processing required action**, **Formatting normal reply**, **Formatting error reply**.

| From | Trigger / guard | Action | To |
|---|---|---|---|
| Idle | reception of a request (from the master) | - | Checking request |
| Checking request | error in frame checking, or frame not addressed to this slave | no reply (discard) | Idle |
| Checking request | error in request data | - | Formatting error reply |
| Checking request | check OK | - | Processing required action |
| Processing required action | error while processing | - | Formatting error reply |
| Processing required action | end of processing [unicast mode] | - | Formatting normal reply |
| Processing required action | end of processing [broadcast mode] | no reply | Idle |
| Formatting normal reply | normal reply sent | - | Idle |
| Formatting error reply | error reply sent | - | Idle |

Notes from 2.4.2 text:
- The slave checks a received request before it acts on it. The errors named are a format error in the request and an invalid action, among others; for such an error "a reply must be sent to the master."
- After the action is done, a unicast request must be answered with a formatted reply.
- "If the slave detects an error in the received frame, no respond is returned to the master."
- Diagnostic counters "are defined and should be managed by any slave" (see part 7).
- 2.4.2 does not show the error reply for a broadcast. The counter diagram (6.1.2) ends with "broadcast -> no response / not broadcast -> exception response", and the counter-3 definition says broadcast errors are counted "even if an exception message is not returned in this case". So: no reply to a broadcast even on error.

### 2.4.3 Time diagram (Fig 9)
Three scenarios: unicast with reply; broadcast followed by turnaround wait; unicast to a slave that does not answer (error detected after the response time-out). Durations of REQUEST/REPLY/BROADCAST depend on frame length and throughput; WAIT and TREATMENT depend on slave processing time. No numbers beyond 2.4.1.

---

## 3. RTU mode (2.5.1)

### General (2.5)
- "All devices must implement the RTU Mode. The ASCII transmission mode is an option." Default set-up must be RTU. Transmission mode and serial port parameters must be the same for all devices on a line.

### Character format (2.5.1, Fig 10-11)
- 11 bits per byte: 1 start, 8 data (LSB first), 1 parity-completion bit, 1 stop. Coding system: 8-bit binary.
- "Even parity is required"; odd parity and no parity may be offered as well. Supporting no parity too is recommended for compatibility with other products. The default must be even parity.
- Without parity: **2 stop bits** (11-bit character preserved). "the use of no parity requires 2 stop bits."
- (2.6.1 words the parity requirement differently, see part 9.)

### Frame layout (Fig 12, 13)
`Address (1) | Function (1) | Data (0..252) | CRC Lo (1) | CRC Hi (1)`. Max 256 bytes. No start/end characters; delimited by silent intervals.

### Timing (2.5.1.1)
- Frames are separated by a silent interval of **at least 3.5 character times** = t3.5.
- The entire frame must be transmitted as a continuous stream of characters.
- If a silent interval of **more than 1.5 character times** (t1.5) occurs between two characters, "the message frame is declared incomplete and should be discarded by the receiver."
- **Fixed-value rule (remark after Fig 13):** the t1.5/t3.5 timers "must be strictly respected" when the baud rate is 19200 Bps or lower. Above 19200 Bps fixed values "should be used", and the recommended ones are **750 us** for the inter-character time-out (t1.5) and **1.750 ms** for the inter-frame delay (t3.5). Reason given: interrupt load of the timers at high baud rates.
- One character is 11 bits (format above). The source gives no formula for character time; derived (not in source): char time = 11 / baud. Examples: 9600 baud t3.5 = 3.5 x 11/9600 = 4.01 ms; 19200 baud t3.5 = 2.01 ms, t1.5 = 0.86 ms.

### RTU transmission state diagram (Fig 14; garbled, reconstructed; master and slave in one diagram)

States: **Initial State**, **Idle** (ready to receive or to emit), **Emission**, **Reception**, **Control and Waiting**. Timers t1.5, t3.5.

| From | Trigger / guard | Action | To |
|---|---|---|---|
| (power-up) | - | start t3.5 | Initial State |
| Initial State | character received | init. and start t3.5 | Initial State |
| Initial State | t3.5 expired | - | Idle |
| Idle | demand of emission | - | Emission |
| Idle | first character received | init. and start t1.5, t3.5 | Reception |
| Emission | emitted character [if last emitted character] | init. and start t3.5 | Idle (via t3.5 expiry; the arrow label is "t3.5 expired" on the Emission/Idle link) |
| Reception | character received | init. and start t1.5, t3.5 | Reception |
| Reception | t1.5 expired | - | Control and Waiting |
| Control and Waiting | character received | flag = frame NOK | Control and Waiting |
| Control and Waiting | t3.5 expired | control frame (CRC, Parity, Slave addr); flag = frame OK or NOK | Idle |
| after the control step | frame OK | processing frame | - |
| after the control step | frame NOK | delete entire frame | - |

Text of the explanation:
- "Transition from Initial State to Idle state needs t3.5 time-out expiration: that insures inter-frame delay."
- Idle is the normal state when neither emission nor reception is active; the link is idle after no activity for at least 3.5 character times.
- In Idle, any character detected is the start of a frame; the end of frame is identified when no more characters arrive for t3.5.
- After end of frame: CRC checked, then the address is analysed; a frame not for the device is discarded. To save processing time the address may be looked at as soon as it arrives, without waiting for the end of the frame; the CRC is then calculated and checked only for frames addressed to the slave, "broadcast frame included".

### Frame validity rules (RTU)
1. A gap > t1.5 between two characters: frame incomplete, discard (2.5.1.1; "should"). In Fig 14 this is Reception -> Control and Waiting on t1.5 expiry; any further character sets "frame NOK", so the frame is deleted at t3.5.
2. The frame ends when silence >= t3.5 follows.
3. At t3.5 the receiver checks CRC, per-character parity and slave address; OK -> process, NOK -> delete.
4. "Partial messages must be detected and errors must be set as a result" (2.5.1.1).

### CRC-16 (2.5.1.2, 6.2.2)
- 16-bit value, appended last, **low-order byte first, then high-order byte** (CRC Hi is the last byte of the message). Example: CRC value 0x1241 is sent as 0x41 then 0x12 (Fig 30).
- Covers the whole message from address to the end of data; applied regardless of parity. Only the 8 data bits of each character are used (not start/stop/parity).
- Algorithm (6.2.2):
  1. Load a 16-bit register with 0xFFFF.
  2. XOR the first message byte with the low-order byte of the register; result into the register.
  3. Shift the register right one bit, zero-filling the MSB; examine the LSB that was shifted out.
  4. If the LSB was 0, repeat step 3. If it was 1, XOR the register with polynomial value **0xA001** (1010 0000 0000 0001), then continue.
  5. Repeat steps 3 and 4 until 8 shifts are done (one byte processed).
  6. Repeat steps 2-5 for the next byte, until all bytes are processed.
  7. The final register content is the CRC.
  8. When placed in the message the upper and lower bytes must be swapped (low byte sent first).
- Flowchart legend: "POLY = 1010 0000 0000 0001 (Generating polynomial = 1 + x^2 + x^15 + x^16)". "In the CRC 16, the 1st byte transmitted is the least significant one."
- Worked example in the source: frame `02 07`, result line "The CRC 16 of the frame is then: 4112" (L2000). The bit-by-bit trace is garbled. Whether 4112 is register value or transmit order is not stated; by comparison with Fig 30 it is most likely the transmit order (bytes 41 12, register 0x1241). Computed on 2026-12-27 from steps 1 to 8 above and, apart from that, with pymodbus 3.17.0: the register is 0x1241 and the bytes sent are 41 12, so 4112 is the transmit order.
- Table-driven C function (6.2.2 "Example"): two 256-entry arrays `auchCRCHi[]` and `auchCRCLo[]`, printed in full in the source (L2053-2097). Init `uchCRCHi = uchCRCLo = 0xFF`; per byte: `uIndex = uchCRCLo ^ byte; uchCRCLo = uchCRCHi ^ auchCRCHi[uIndex]; uchCRCHi = auchCRCLo[uIndex];` return `(uchCRCHi << 8) | uchCRCLo`. "This function performs the swapping of the high/low CRC bytes internally ... the CRC value returned from the function can be directly placed into the message for transmission" (the returned value's low byte is sent first).
- The listing has conversion typos (`puchMsgg++`, `auchCRCHi[uIndex}`) and declares `auchCRCLo` as `static char`.

---

## 4. ASCII mode (2.5.2)

- Purpose: used when the physical link or device capabilities do not allow the RTU timer requirements. Less efficient (2 chars per byte). Example: byte 0x5B is sent as 0x35 ('5') and 0x42 ('B').
- Character format: 10 bits: 1 start, **7 data bits** (LSB first), 1 parity-completion bit, 1 stop. Coding: hexadecimal, ASCII characters '0'-'9', 'A'-'F' (4 data bits per character).
- Parity wording identical to RTU: even required, odd/none may be used, recommended to also support none, default must be even; no parity requires **2 stop bits** (Fig 15-16).
- The allowed characters in all fields except delimiters are hex 0-9, A-F, ASCII-coded (2.5.2.1). The source does not say whether lower-case a-f is accepted.

### Frame (Fig 17)
`':' (1 char, 0x3A) | Address (2 chars) | Function (2 chars) | Data (0..2x252 chars) | LRC (2 chars) | CR (0x0D) LF (0x0A)`. Max 513 characters.
- "The LF character can be changed using a specific MODBUS application command (see MODBUS application protocol specification)." The command itself is not described here.
- Devices monitor the bus continuously for ':'; after it, each device decodes characters until end-of-frame.

### Inter-character timeout (2.5.2.1)
Up to one second may pass between two characters of a message. "Unless the user has configured a longer timeout, an interval greater than 1 second means an error has occurred." The text adds that some wide-area networks may need 4 to 5 seconds. So the default is 1 s, user-configurable to longer. The text does not say what the receiver does beyond "an error has occurred" (implied: discard the partial frame).

### ASCII state diagram (Fig 18; garbled, reconstructed; master and slave in one)
States: **Idle**, **Reception**, **Waiting "End of Frame"**, **Emission**.

| From | Trigger / guard | Action | To |
|---|---|---|---|
| Idle | reception of ':' | empty reception buffer | Reception |
| Reception | reception of ':' | empty reception buffer | Reception |
| Reception | reception of a character | concatenate character into reception buffer | Reception |
| Reception | reception of CR | - | Waiting "End of Frame" |
| Waiting "End of Frame" | reception of ':' | empty reception buffer | Reception |
| Waiting "End of Frame" | reception of LF | control frame (LRC, Parity, Slave addr.); if OK: processing frame; if NOK: delete entire frame | Idle |
| Idle | emission demand | sending of ':' | Emission |
| Emission | sending of all characters | sending of CR | Emission |
| Emission | emission end | sending of LF | Idle |

Text: every ':' received starts a new message. A message that was being received at that moment "is declared incomplete and it is discarded", and reception starts again with a fresh buffer. After end of frame the LRC is checked, then the address; a frame not for the device is discarded. The address field can be analysed as soon as it is received.

### LRC (2.5.2.2, 6.2.1)
- One byte (8-bit binary), sent as **2 ASCII characters, high-order character first, then low-order**, placed before CR LF. Example: LRC 0x61 -> '6' (0x36) then '1' (0x31) (Fig 29).
- Computed over the message **excluding the leading ':' and the trailing CR LF**. 2.5.2.2 says "performed on the ASCII message field contents", but 6.2.1 and its C function work on 8-bit binary bytes (address, function, data decoded from hex pairs). Applied regardless of parity.
- Procedure (6.2.1): (1) add all bytes into an 8-bit field, discarding carries; (2) subtract the sum from 0xFF (ones complement); (3) add 1 (twos complement). C given: `uchLRC = 0; while(len--) uchLRC += *msg++; return (unsigned char)(-((char)uchLRC));`.
- The receiver recalculates and compares; unequal = error.

---

## 5. Error checking and error handling (2.6)

- Two kinds: **parity** "should be applied to each character"; **frame checking** (LRC or CRC) "must be applied to the entire message".
- Both are generated by the emitting device (master or slave) and checked by the receiving device for each character and the whole frame.
- **Slave on a transmission error**: "the message will not be acted upon. The slave will not construct a response to the master." So bad CRC/LRC/parity gives a silent discard; the master's time-out expires and the master program handles it. "A message addressed to a nonexistent slave device will also cause a timeout."
- **Master**: waits a user-configured Response time-out, long enough for any slave to respond normally (unicast). It checks parity and frame check on replies; a frame error leads to "Processing error" and a retry may be performed (2.4.1).
- Parity (2.6.1): count of 1 bits over the data bits (7 for ASCII, 8 for RTU); the parity bit makes the total even or odd; the receiver sets an error if the count differs from the configured one; all devices on the line must use the same parity method. Parity detects only an odd number of flipped bits. Example: data 1100 0101 (four 1s): even parity bit 0, odd parity bit 1. No parity: no parity bit, one additional stop bit.
- Application errors (illegal function/address/value, processing failure): a slave in unicast replies with an exception (2.4.2 "a reply must be sent"). Exception codes are in the Application Protocol spec, not here.

---

## 6. Physical layer and implementation classes

### 3.1-3.2 Interface and rates
- A new solution "should implement" an EIA/TIA-485 (RS485) interface in two-wire configuration; some devices may add a 4-wire RS485 interface; a device may also implement RS232 (3.1). RS232 only for short point-to-point (typically < 20 m, 3.3.5).
- **Baud rates (3.2): 9600 and 19200 are required, 19200 is the required default.** Optional: 1200, 2400, 4800, ... 38400, 56 K, 115 K, ... Each implemented rate must be accurate to better than 1% when transmitting and accept 2% error when receiving.

### 3.3.2 Two-wire
- Only one driver may transmit at any time; a third conductor, Common, interconnects all devices.
- Circuits: D1 (EIA-485 B/B'; V1 > V0 for binary 1 = OFF), D0 (A/A'; V0 > V1 for binary 0 = ON), Common (C/C'). The names D0, D1, Common must be used in device documentation.
- Optional: 5..24 V DC supply; PMC (Port Mode Control, TTL): open circuit = 2W mode, low = 4W or RS232 mode.

### 3.3.3 Four-wire (optional)
- Two one-direction pairs: master pair RXD1/RXD0 (received by slaves only), slave pair TXD1/TXD0 (received by the master only), plus Common. Only one driver at a time. Pairs are crossed at the master (3.3.3.1). Not "RS422". A 4W bus can be wired as 2W by joining TxD0 with RxD0 and TxD1 with RxD1 (3.3.3.2).

### RS232 (3.3.4, 3.3.5)
Required signals: Common, RXD, TXD; CTS, DCD, DSR, DTR, RTS optional. Device documentation must say whether it is DCE or DTE.

### 3.4 Multipoint (firmware-relevant extracts)
- 32 devices always allowed without repeater; more if unit loads allow (documented) (3.4.1). Polarization reduces the maximum by 4 (3.4.6).
- Max trunk length 1000 m at up to 9600 baud, AWG26 or wider (3.4.3). Drops never more than 20 m.
- **Termination (3.4.5)**: required near both ends of the trunk, max 2 LT per balanced pair, none on drops; 150 ohm (0.5 W) resistor, or 1 nF (10 V min) series capacitor with a 120 ohm (0.25 W) resistor when polarization is used; in 4W each pair terminated at each end; none for RS232.
- **Polarization (3.4.6)**: undriven lines are noise-sensitive. Each device "must be documented" as to whether it needs polarization and whether it can provide it. If needed: pull-up to 5 V on D1 and pull-down to Common on D0, **450 to 650 ohm** each, at one location only (generally master or its tap); other devices "must not implement any polarization".
- Common connected to protective ground, preferably at one point (3.4.4). Cables shielded (3.6); Category 5 usable to 600 m. Connectors: RJ45 (recommended in class table) or D9 (3.5; 2W RJ45: pin 4 D1, pin 5 D0, pin 8 Common, pin 7 VP recommended, pin 3 PMC optional).
- **Visual diagnosis (3.7)**: communication LED required (on during frame reception or sending; yellow); error LED recommended (red; on = internal fault, flashing = other fault such as communication or configuration error); device status LED optional (green, on = powered). The table is scrambled; requirement levels are assigned by row order.

### 4.2 Documentation
User guide must document: implemented requests, operating modes, visual diagnostics, reachable registers and function codes, installation rules; options (transmission mode, parity, baud rates, circuits, interfaces, device count > 32); an important warning about unique addresses.

### 5. Implementation classes (table partially garbled; reconstructed)

"Each device on a MODBUS Serial Line must respect all the mandatory requirements of a same implementation class." The regular class "must provide configuration capabilities."

| Parameter | BASIC | REGULAR | Default |
|---|---|---|---|
| Addressing | Slave: configurable address 1..247. Master: able to address a slave from 1 to 247 | Same as Basic | - |
| Broadcast | Yes | Yes | - |
| Baud rate | 9600 (19200 is also recommended) | 9600, 19200 + additional configurable baud rates | 19200 (if implemented, else 9600) |
| Parity | EVEN | EVEN + possibility to configure NO and ODD | EVEN |
| Mode | RTU | RTU + ASCII | RTU |
| Electrical interface | RS485 2W-cabling or RS232 | RS485 2W-cabling (and 4W-cabling as an additional option) or RS232 | RS485 2W-cabling |
| Connector type | RJ45 (recommended) | not separately listed (garbled) | - |

---

## 7. Diagnostic counters (Appendix A, 6.1)

Counters are read via the Diagnostics function (function code 08), one sub-function per counter; **sub-function 0x0A clears all counters** (6.1.1). All count "since its last restart, clear counters operation, or power-up". Counters "should be managed by any slave" (2.4.2).

| Counter | Sub-func | Name | Definition (text) |
|---|---|---|---|
| CPT1 (1) | 0x0B | Return Bus Message Count | Messages the device has detected on the bus. **Messages with bad CRC are not taken into account.** |
| CPT2 (2) | 0x0C | Return Bus Communication Error Count | CRC errors. Also incremented on a character-level error (overrun, parity error) and on message length < 3 bytes (CRC cannot be computed). |
| CPT3 (3) | 0x0D | Return Slave Exception Error Count | Modbus exception errors detected by the device; includes errors detected in broadcast messages even though no exception is returned then. |
| CPT4 (4) | 0x0E (printed "0xOE") | Return Slave Message Count | Messages addressed to the device, **including broadcast**, that it has processed. |
| CPT5 (5) | 0x0F | Return Slave No Response Count | Messages for which the device returned no response (neither normal nor exception). "Then, this counter counts the number of broadcast messages it has received." |
| CPT6 (6) | 0x10 | Return Slave NAK Count | Messages addressed to the device for which it returned a NAK exception. |
| CPT7 (7) | 0x11 | Return Slave Busy Count | Messages addressed to the device for which it returned a Slave Device Busy exception. |
| CPT8 (8) | 0x12 | Return Bus Character Overrun Count | Messages addressed to the device that it could not handle due to a character overrun (characters arriving faster than they can be stored, or a character lost to a hardware malfunction). |

(Column layout scrambled in conversion; names are paired with descriptions by order, which matches the sub-function and counter numbering.)

### 6.1.2 Counter management diagram (severely garbled; best-effort reading, treat as indicative)

Per received message, slave side:
1. Character overrun during reception -> **CPT8 + 1**. (A fragment mentions a reception maximum of "255 characters"; garbled, not confirmed.)
2. At end of frame: error on at least one frame character (parity/overrun-type) -> **CPT2 + 1**.
3. Else, length < 3 bytes -> **CPT2 + 1**.
4. Else, CRC incorrect -> **CPT2 + 1**.
5. Else (valid frame) -> **CPT1 + 1**.
6. If slave number = 0 or = my slave number the flow continues; otherwise it stops (frame not for us).
7. CPT4 + 1 and CPT5 + 1 appear in the flow after the address test. By their definitions: CPT4 for every message addressed to us or broadcast; CPT5 for broadcasts (no response). The exact placement is not recoverable.
8. Unicast checks as drawn: function code not known -> exception 1; length incorrect -> exception 3; addressing incorrect -> exception 2; data incorrect -> exception 3; each -> **CPT3 + 1**. Then application processing; a processing error -> CPT3 + 1.
9. Broadcast checks as drawn: function code not known; function code prohibited in broadcasts; length incorrect; addressing incorrect; data incorrect (each -> CPT3 + 1); processing error -> CPT3 + 1. End: broadcast -> no response; otherwise normal or exception response.
10. Increment points for CPT6 (NAK) and CPT7 (Busy) cannot be recovered from the figure.

---

## 8. Implementation notes for MinModbus (own notes, NOT from the source)

1. **Detecting t3.5 on a polled Stream**: record `micros()` when a byte is read; frame end = `now - lastByteTime >= t3.5` at a poll. On AVR the HardwareSerial RX ring buffer hides true arrival times (the timestamp is the poll time), so t1.5 cannot be measured exactly; only t3.5 is practical, as long as the loop polls often enough. Decision for the owner: enforce t1.5 as far as polling allows, or t3.5 only (document the trade-off).
2. Compute t1.5/t3.5 from baud as 1.5 x and 3.5 x (11 x 1e6 / baud) us up to 19200 baud; use fixed 750 us / 1750 us above 19200 (spec recommends this). With no parity (2 stop bits) the character is still 11 bits. ASCII needs no character-time timers, only the 1 s inter-character timeout (configurable).
3. Start t3.5 after power-up (Initial State) and after our own transmission ends (Fig 14), before accepting or sending the next frame. "Transmission ended" means the last stop bit has left the UART (e.g. flush/TX-complete), not just that the buffer is empty.
4. **Master timers**: Response time-out (spec: typically 1 s to several seconds at 9600, user-set) and Turnaround delay after a broadcast (typically 100-200 ms; must be < response time-out). Both polled with `millis()`. A reply from the wrong address is ignored while the time-out runs. Retry count and whether to retry after a frame error are our policy (the spec only says a retry may be performed).
5. **Master reply matching**: address equals request address; function equals request function, or request function | 0x80 (exception; the 0x80 rule is from the application spec, not here); CRC/LRC OK. Address-0 requests never expect a reply.
6. **Slave and broadcast**: execute broadcast writes, never answer (not even errors), update counters as in part 7. The PDU core needs a per-function "allowed in broadcast" flag; the application spec decides which.
7. One bus has exactly one master (2.1). A single Stream cannot act as master and slave at the same time; only separate Streams/buses can host both roles.
8. **RS-485 driver enable (2-wire)**: the source defines no DE/RE timing. Assert DE before the first byte and release it only after the last stop bit has left the shifter, then start t3.5. On a 4W bus the master and slave pairs are separate drivers.
9. **Early address filtering** is allowed (2.5.1.1, 2.5.2.1): skip CRC for frames not addressed to us, but still wait for end-of-frame (t3.5 / CR LF) to resynchronise.
10. **Buffers**: RTU buffer up to 256 bytes (spec max); ASCII can decode on the fly into the same binary buffer, so 513 characters never need storing. A smaller `MODBUS_*` size is possible but then oversize frames must be dropped or answered with an exception.
11. **CRC**: bitwise (no table) costs CPU but no flash; the two 256-byte tables cost 512 bytes of flash. Choose by build flag. LRC is trivial.
12. **Gateway**: on the serial side it is the single master of that bus, so it must serialize requests (queue TCP requests), apply the serial response time-out and broadcast turnaround delay, regenerate CRC/LRC, drop the TCP header, and map unit id to slave address (mapping and the gateway exception codes are in other documents). A broadcast should not make it wait for a reply. RTU<->ASCII conversion needs re-encoding and checksum recalculation.
13. **Counters**: eight 16-bit counters = 16 bytes RAM; make them optional (spec says "should").
14. A reasonable target: Regular class (RTU default, ASCII optional, 9600/19200, even/odd/none, 2-wire RS485). Minimum for Basic: RTU, even parity, 9600, address 1..247, broadcast.

---

## 9. Ambiguities and conversion problems

1. **Figs 7, 8, 14, 18 (state diagrams)** come out as scattered fragments; the tables above are reconstructions from fragments plus the explanatory paragraphs. Least certain: arrows around Initial State/Idle after emission in Fig 14, and whether the master returns to Waiting for reply after a frame error (the text only says a retry may be performed).
2. **Parity wording is inconsistent**: 2.5.1/2.5.2 say even is required, no parity recommended to support too; 2.6.1 says "Even (required) or Odd Parity checking, or No Parity checking (recommended)". The class table: Basic = EVEN only, Regular = EVEN + NO + ODD.
3. **Fig 13 label "3.5 char / 4.5 char"** near the frame end is unexplained in the text.
4. **t1.5**: "more than 1.5 character times" = frame incomplete, but wording is "should be discarded", whereas the timers "must be strictly respected" at <= 19200 baud.
5. **Fixed timer values**: the microsecond sign is garbled ("750?s"); intended 750 microseconds and 1.750 ms.
6. **Broadcast functions**: only "necessarily writing commands"; no list here.
7. **LRC**: 2.5.2.2 says computed on "the ASCII message field contents"; Appendix B code works on binary bytes. Binary-byte reading is the consistent one.
8. **CRC worked example (6.2.2)**: bit trace garbled; result "4112" ambiguous between register value and transmit order (likely transmit order). Unverified.
9. **CRC C listing typos**: `*puchMsgg++`, `auchCRCHi[uIndex}`, `static char auchCRCLo[]`.
10. **Counter table (6.1.1)**: columns scrambled; "0xOE" has the letter O.
11. **Counter diagram (6.1.2)**: heavily garbled (overprint such as "CCPPTT11 ==CCPPT1T1+ 1+ 1" = CPT1 = CPT1 + 1 twice). The "255 characters" limit, the exact placement of CPT4/CPT5, and the CPT6/CPT7 increments are not recoverable. Check the original PDF.
12. **Class table (5)**: columns merged; the Regular connector cell and the "Same as Basic" cell are inferred.
13. **Visual diagnosis table (3.7)**: rows scrambled.
14. **Not in this document**: function codes, exception codes, the ASCII delimiter-change command, a character-time formula, RS-485 DE timing, a mandatory response time-out value, TCP mapping. They are in the Application Protocol spec ([1]) or left to the implementer.
15. Appendix lettering jumps (A, B, then "Appendix E - References"); C and D do not exist in this edition.
