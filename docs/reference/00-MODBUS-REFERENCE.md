# MinModbus: Modbus reference for implementation

Written 2026-12-21. Summary of the standards in `.work/standards/`, for designing MinModbus as a
**server (slave), client (master) and gateway** library over **RTU, ASCII and TCP**, all sharing
one PDU core. This file summarises and cross-checks; the detail, with section citations, is in the
per-document files:

| File | Source | Read by |
|---|---|---|
| [10-application-protocol.md](10-application-protocol.md) | MODBUS Application Protocol V1.1a (2004) | Sonnet agent |
| [20-serial-line.md](20-serial-line.md) | MODBUS over Serial Line V1.0 (2002) | Sonnet agent |
| [30-tcp-messaging.md](30-tcp-messaging.md) | MODBUS Messaging on TCP/IP Implementation Guide V1.0a (2004) | Sonnet agent |
| [40-pi-mbus-300.md](40-pi-mbus-300.md) | Modicon PI-MBUS-300 Rev J (1996), legacy | Sonnet agent |
| [50-secondary-sources.md](50-secondary-sources.md) | Chipkin "Modbus for Field Technicians" (2010); Modicon web guide capture (2000); Object Messaging for MODBUS/TCP V1.1 (2004) | Haiku agent |
| [60-diff-application-protocol.md](60-diff-application-protocol.md) | V1.1a → **V1.1b3** (2012) changes | Sonnet agent |
| [61-diff-serial-and-tcp.md](61-diff-serial-and-tcp.md) | Serial V1.0 → **V1.02** (2006); TCP V1.0a → **V1.0b** (2006) changes | Sonnet agent |
| [70-tcp-security.md](70-tcp-security.md) | MODBUS/TCP Security (mbaps), MB-TCP-Security-v36 (2021) | Sonnet agent |
| [71-semi-e54-9.md](71-semi-e54-9.md) | SEMI E54.9-0303, Modbus/TCP profile for semiconductor sensor/actuator networks | Haiku agent |

**The standards themselves are not in this repository.** They are copyrighted by their publishers.
The Modbus specifications are free to download from modbus.org; PI-MBUS-300, the secondary sources
and SEMI E54 come from their own publishers. Paths under `.work/` below and in the other files are
the maintainer's local, git-ignored working copies, named only to record where the text came from.
The PDFs were converted to text with `pdftotext -layout` and `antiword`. Many tables and all state
diagrams came out scrambled; the agents rebuilt them and said where. See section 11 for what was
checked.

**Versions.** The files 10, 20 and 30 were extracted from the older editions (V1.1a, V1.0,
V1.0a). The current editions (Application Protocol **V1.1b3**, Serial Line **V1.02**, TCP guide
**V1.0b**) were compared against them in files 60 and 61, and this summary follows the current
editions. What the comparison found:
- **V1.1b3** has real fixes: limits, the FC 43 exception form, and FC 20/21 ranges (see section 10).
  It renames slave → server throughout (FC 17 "Report Server ID", exceptions 04 and 06 "SERVER
  ...") and adds no function codes, sub-functions or exception codes.
- **Serial V1.02** and **TCP V1.0b** contain clarifications and typo fixes only, with no change in
  behaviour.
Where file 10, 20 or 30 disagrees with 60 or 61, 60 and 61 win.

Notation: §x.y = section of the source; [AP] Application Protocol, [SL] Serial Line, [TCP] TCP
guide, [PI] PI-MBUS-300, [FT] Field Technicians. "Proposal" marks my suggestions, which are the
owner's to decide.

---

## 1. Architecture the standards imply

```
           roles                         shared core                   framings (ADU)
  +------------------+                                           +---------------------------+
  | Server (slave)   |--+                                    +-->| RTU   addr | PDU | CRC16   |  Stream
  +------------------+  |   +-----------------------------+  |   +---------------------------+
  | Client (master)  |--+-->| PDU: FC + data              |--+-->| ASCII ':' hex(addr|PDU|LRC) CR LF |  Stream
  +------------------+  |   | encode/decode, limits,      |  |   +---------------------------+
  | Gateway          |--+   | exceptions (FC | 0x80)      |  +-->| TCP   MBAP(7) | PDU       |  Client/Server
  | = server on one  |      +-----------------------------+      +---------------------------+
  |   side, client   |
  |   on the other   |
  +------------------+
```

- The PDU is "independent of the underlying communication layers" [AP §4.1]. Only the ADU differs:
  serial adds a 1-byte address and CRC/LRC; TCP replaces both with the 7-byte MBAP header [TCP §3.1.2].
- Request and response share the same field layouts, with directions swapped, so **one function
  table (FC → request layout, response layout, limits, broadcast-allowed flag) can drive server,
  client and gateway**.
- The **gateway** carries the PDU unchanged. The maximum PDU is the same (253) on both sides, so
  nothing is re-fragmented. It rewrites only the ADU: MBAP ↔ address + CRC/LRC, unit id ↔ slave
  address [AP §7 notes, TCP §4.4.1.2].
- Serial is strictly **one master per bus, one transaction at a time** [SL §2.1]. A Stream is
  therefore either a master port or a slave port, never both. TCP allows several outstanding
  transactions per connection (1..16) [TCP §4.4.1.2], and a gateway must serialise them onto the
  serial line [TCP §4.4.1.2].

## 2. Sizes

| Item | Value | Source |
|---|---|---|
| Max PDU | **253** bytes | [AP §4.1] (256 − address − CRC) |
| Max RTU ADU | **256** bytes | [AP §4.1], [SL §2.5.1] |
| Max ASCII frame | **513** characters (data 0..252 bytes) | [SL §2.5.2.1] |
| Max TCP ADU | **260** bytes (253 + 7) | [AP §4.1]; the TCP guide itself states no max [TCP §1.3] |
| MBAP header | 7 bytes: TI 2, PI 2 (=0), Length 2 (= 1 + PDU), UI 1 | [TCP §3.1.3] |
| Read coils/inputs (01/02) | 1..2000 | [AP §6.1-6.2] |
| Read registers (03/04) | 1..125 | [AP §6.3-6.4] |
| Write coils (15) | 1..1968 | [AP §6.11] |
| Write registers (16) | 1..123 (V1.1b3; V1.1a's table said 120) | [AP §6.12] |
| Read/Write (23) | read 1..125, write 1..121 (V1.1b3; V1.1a's table said "≈118") | [AP §6.17] |
| File record (20 / 21) | byte count 0x07..0xF5 (20), 0x09..0xFB (21, new in V1.1b3); file number 1..0xFFFF; records 0..9999 | [AP §6.14-6.15] |
| FIFO (24) | ≤ 31 values | [AP §6.18] |
| Event log (12) | 0..64 event bytes | [AP §6.10] |

All the maxima above fill the 253-byte PDU. A device may support smaller limits. Note that
PI-MBUS-300's Modicon devices took only 800 coils / 100 registers on writes [PI App. B]. A smaller
`MODBUS_*` buffer is a documented deviation: the server answers 03 to larger quantities (proposal),
and the client simply never asks for more.

ASCII can be decoded into the binary buffer as it arrives, so 513 characters never need storing
[SL notes]. One 256-byte buffer (260 for TCP) covers every role and framing.

## 3. Addressing

**Serial address** [SL §2.2, PI p.10]: 0 = broadcast, 1..247 = slaves, 248..255 reserved. The
master has no address.

**TCP Unit Identifier** [TCP §4.4.1.2]:
- Direct TCP server: the UI is "useless". Clients should send 0xFF, and 0 "is also accepted". The
  server copies the UI into the response, and the client ignores it.
- Through a gateway: UI = the serial slave address. A gateway discards a PDU with a non-significant
  UI (0xFF).
- Not specified: what a gateway does with UI 0 (broadcast). Whether a plain server should filter on
  UI is also not specified.

**Data addresses**: the PDU address is 0..65535, and data-model item *X* is sent as *X − 1*
[AP §4.4]. "Holding register 40001" is PDU address 0 of FC 03. The 4xxxx prefix is never sent
[PI p.18, FT §3]. The API should use PDU addresses and document the offset (proposal).

**Byte and bit order**: big-endian per 16-bit item [AP §4.2]; bits packed LSB-first, unused high
bits zero-filled [AP §6.1]. The order of 32-bit values and floats across two registers is a
**convention between devices**, not part of the standard [FT §6, §21].

## 4. Function codes: proposed tiers

| Tier | FCs | Why |
|---|---|---|
| **Core** | 01, 02, 03, 04, 05, 06, 15, 16 | Basic data access, needed by both roles |
| **Useful, small** | 22 Mask Write, 23 Read/Write, 43/14 Device ID | Built from the core primitives; 43/14 fits a flash table (mandatory objects 0x00 VendorName, 0x01 ProductCode, 0x02 MajorMinorRevision) [AP §6.21] |
| **Serial diagnostics** | 07, 08 (subs 00-04, 0A-12, 14), 11, 12, 17 | "Serial line only" [AP §6.7-6.13]; counters and event log cost RAM; "should" be managed by slaves [SL §2.4.2] |
| **Niche** | 20/21 File Record, 24 FIFO | Need application callbacks, not a register table |
| **Not to implement** | 09, 10, 13, 14, 18, 19 (no layout in any document) [PI §3]; 41, 42, 90, 91, 125-127 reserved [AP Annex A]; 43/13 CANopen (format not in the spec) | |

User-defined FC ranges are 65..72 and 100..110 [AP §5]. A client that sends user-defined or raw
PDUs costs little and makes the client general (proposal).

**Broadcast**: [SL §2.1] says only that broadcast requests "are necessarily writing commands".
[PI §2.1] allows broadcast for **05, 06, 15, 16** only and says "not supported" for every other
documented FC, including 22 and 23. Proposal: allow broadcast for 05, 06, 15, 16 only.

## 5. Server rules

**Validation order** (per-FC diagrams, [AP §3]): FC supported? → **01**; quantity / value / byte
count? → **03**; address range incl. start + quantity? → **02**; execute → **04**.
Exceptions to this order: FC 22 and 24 check the address (02) before the value (03); FC 08 checks
the sub-function together with the FC (01). The generic Fig. 9 draws address before value, which
contradicts the per-FC figures; follow the per-FC ones.

Notes:
- `start + quantity` can exceed 65535, so check it with wider or overflow-safe arithmetic.
- FC 05 accepts exactly 0x0000 or 0xFF00; any other value → 03.
- On FC 15/16/23, check the byte count against the quantity (else 03). Also check it against the
  bytes actually received; the spec doesn't require this, but it is a sensible extra (proposal).

**No response at all** when:
- the frame fails CRC, LRC or parity, or is too short [SL §2.6, AP §7]
- the frame is addressed to another slave [SL §2.4.2]
- the request was a broadcast, even if processing failed [SL §2.4.2, §6.1.2]
- the device is in Listen Only mode (FC 08/04), apart from FC 08/01, which leaves it [AP §6.8.1]
- on TCP: the MBAP is bad or PI ≠ 0 (silent discard) [TCP §4.4.2.2]

**TCP server specifics** [TCP §4.4.2]:
- exception 06 when no transaction slot is free
- copy TI, PI and UI into the response; Length = PDU + 1
- listen on port 502 (mandatory), plus a configurable extra port (recommended)
- when the connection limit is reached, close the oldest unused connection (recommended)

## 6. Client (master) rules

**Serial master state machine** [SL §2.4.1]: Idle → (unicast sent) Waiting for reply, with the
response timeout running → Processing reply → Idle. Broadcast sent → Waiting turnaround delay →
Idle.
- A reply from an unexpected slave is ignored while the timer keeps running.
- When the timeout expires, an error is raised and a retry is possible. The retry count is local
  policy.
- Typical values: response timeout 1 s to several seconds at 9600 baud; turnaround delay
  100..200 ms. The turnaround delay should be shorter than the response timeout.

**TCP client** [TCP §4.4.1]:
- Allows 1..16 outstanding transactions, matched by TI. One is allowed and is the no-heap choice
  (proposal).
- No timeout value is specified "deliberately". It should exceed the expected maximum response
  time.
- An exception response counts as a *positive* confirmation; a wrong FC or bad format counts as
  *negative*.

**What the client must keep** until the response is checked: FC, start address, quantity,
sub-function / MEI code, and the serial address or TI. Responses to 01-04, 23 and 24 carry only a
byte count [AP §6].

**Response checks** [AP §6 table, TCP §4.4.1.3]:
1. Framing is valid (CRC/LRC, or TI matching a pending transaction and PI = 0); the address
   matches.
2. FC equals the request FC, or the request FC | 0x80 followed by one exception byte.
3. Per-FC structure:
   - byte count = ceil(Q/8) for 01/02, and 2Q for 03/04/23
   - 05/06/22/21 echo the request
   - 15/16 echo the address and quantity
4. Some timeouts are expected outcomes, not errors:
   - every broadcast (none is sent at all)
   - FC 08/04 Force Listen Only
   - FC 08/01 when the server was in listen-only mode

**Exceptions the client may see**: 01-04 generic; 05/06 only for program commands (06 = the client
decides when to retry); 07 NAK (legacy); 08 file-record parity; 0A/0B from gateways.

## 7. Gateway

What the standards give:
- UI = serial slave address (from [TCP §4.4.1.2]).
- The gateway must make TCP's several outstanding transactions fit serial's one at a time (from
  [TCP §4.4.1.2]).
- It answers with the request's TI and UI (from [TCP §3.1.3]).
- Exception 0A means "gateway path unavailable: misconfigured or overloaded"; 0B means "target
  device failed to respond" [AP §7].

What they leave to us: when to send 0A versus 0B, timeouts, queue size, broadcast via UI 0, and
serial → TCP routing (a serial address mapped to an IP and UI).
- Proposal for TCP → serial:
  - queue requests up to N; when the queue is full, return 06
  - serial timeout → 0B
  - no route or port unusable → 0A
  - UI 0 → serial broadcast, wait the turnaround delay, and send no TCP response (owner decides)
- [FT §8] notes a gateway has no way to say "stale data". Answering from a cache is a policy the
  owner decides; it is not in the standards.

## 8. Framing details (summary; full text in 20/30)

**RTU** [SL §2.5.1]:
- 11-bit characters: 8 data bits plus even parity (default and required); no parity needs 2 stop
  bits. 19200 baud is the default; 9600 and 19200 are required.
- Frames are separated by ≥ t3.5. A gap > t1.5 inside a frame makes it incomplete ("should
  discard").
- Above 19200 baud use fixed t1.5 = 750 µs and t3.5 = 1750 µs; at or below 19200 the character
  times are "strict".
- After power-up and after its own transmission, a node waits t3.5 before it is idle [SL Fig 14].
- The address can be checked early, and the CRC only for our own frames and broadcasts.

**CRC-16**:
- Init 0xFFFF, poly 0xA001 (reflected), low byte sent first [SL §6.2.2, PI §6.2].
- Checked here by running the algorithm: `02 07` → register 0x1241, sent `41 12` (matches the
  spec's example); "123456789" → 0x4B37.
- Bitwise needs no table; the table method needs 2 × 256 bytes of flash.

**ASCII** [SL §2.5.2]:
- 7 data bits plus parity.
- Frame: `:` + hex pairs + LRC + CR LF. The LF can be changed with FC 08/03.
- A `:` always restarts the frame. More than 1 s between characters is an error (configurable;
  WANs may need 4-5 s).
- LRC = two's complement of the 8-bit sum of the *binary* bytes (address..data), sent high nibble
  first. V1.02 states explicitly that it is computed before the ASCII encoding.
- Checked here: `11 03 00 6B 00 03` → 0x7E.
- Lower-case hex is not mentioned anywhere (proposal: accept it, send upper case).

**TCP** [TCP §3-4]:
- Read the 7-byte header, then Length − 1 more bytes. An ADU may arrive split; one ADU per segment
  is "advised".
- TCP_NODELAY, SO_KEEPALIVE and SO_REUSEADDR are recommended where the Arduino stack exposes them.
  Otherwise use an application idle timeout against half-open connections [TCP §4.2.2, §4.3].

**RS-485** [SL §3]:
- DE/RE timing is not specified. Release the driver only after the last stop bit has left (not
  when the buffer is empty), then start t3.5.
- The bus needs 120/150 Ω termination at both ends and polarisation at one point only
  (450..650 Ω).

## 9. Diagnostic counters (if FC 08/11/12 are built)

Eight 16-bit counters, read with FC 08 subs 0x0B..0x12 and cleared with 0x0A and at power-up
[AP §6.8.1, SL §6.1]:

| Counter | FC 08 sub | Counts |
|---|---|---|
| Bus message | 0x0B | Valid frames on the bus |
| Bus comm error | 0x0C | CRC errors, plus character errors and frames < 3 bytes [SL] (CRC only [PI]) |
| Exception | 0x0D | Exceptions, including ones not sent because of broadcast |
| Slave message | 0x0E | Frames for us, broadcast included |
| No response | 0x0F | Frames we didn't answer, broadcasts included |
| NAK | 0x10 | NAK exceptions returned |
| Busy | 0x11 | Busy exceptions returned |
| Char overrun | 0x12 | Overruns |

Also needed: the event counter (FC 11, counted on successful completion), the event log (64 bytes,
FC 12), the diagnostic register, the listen-only flag and the ASCII delimiter. That is about
90 bytes of RAM with the event log and about 20 without (derived), so it should be compile-time
optional (proposal).

## 10. Conflicts and errata found

"V1.1b3" in the last column means the current edition settles the question.

| # | Issue | Where | Proposed reading |
|---|---|---|---|
| 1 | FC 16 max quantity 0x78 (table) vs 0x7B (diagram) | [AP V1.1a] | **Fixed in V1.1b3: 123 everywhere** (checked, line 1869 of the V1.1b3 text). Client may still choose ≤ 120 for old devices |
| 2 | FC 23 max "≈0x76" (table) vs 0x7D read / 0x79 write (diagram) | [AP V1.1a] | **Fixed in V1.1b3: read 125, write 121** (checked, lines 2384-2445) |
| 3 | Fig. 9 order address→value vs per-FC value→address | [AP §4.5] | Unchanged in V1.1b3. Follow the per-FC figures |
| 4 | FC 43 exception printed as 3 bytes (0xAB, 0x0E, code) | [AP §6.19] | **Fixed in V1.1b3: standard 2 bytes** (checked). Client may still tolerate the 3-byte form from old devices |
| 5 | Exception 07 NAK used but missing from the table | [AP §7] vs [PI App. A] | Unchanged in V1.1b3. Defined in PI: NAK for program commands |
| 6 | FC 12 example says 0x20 = listen-only; definition says 0x04 | [AP §6.10], [PI] | Unchanged in V1.1b3. Use the definition (0x04) |
| 6a | FC 06 value printed "0x0000 or 0xFFFF"; FC 04 "approx. 125" | [AP V1.1a] | **Fixed in V1.1b3**: "0x0000 to 0xFFFF", "1 to 125" |
| 6b | FC 21 byte count: table now 0x09..0xFB, Fig. 25 still 0x07..0xF5 | [AP V1.1b3 §6.15] | New inconsistency. Table value (0x09..0xFB fits the PDU exactly) (checked) |
| 6c | §4.1 exception PDU formula: second field still printed `request_data` | [AP V1.1b3 §4.1] | Typo; the field is the exception code |
| 6d | CANopen MEI 13 limit 256 → 253 bytes | [AP V1.1b3 §6.20] | No effect (MEI 13 not planned) |
| 7 | Mask Write formula printed without the second NOT | [PI], web guide | [AP §6.16]: `(cur AND and) OR (or AND NOT and)` |
| 8 | Parity "required even" vs "no parity recommended" | [SL §2.5.1, §2.6.1] | Not a conflict: even required and default; also supporting none is recommended (checked in the text) |
| 9 | Bus comm error count: CRC only [PI] vs also char errors and short frames [SL] | [PI], [SL §6.1] | [SL], the newer document |
| 10 | Read Device ID: Fig. 30 checks Object Id (02) before the code (03), but the text says an unknown id restarts from 0 for stream access | [AP §6.21] | Follow the text |
| 11 | TCP: "keep connections open" vs "client closes when communications end" | [TCP §4.2.1] | Keep open; close on idle timeout or on request |

## 10a. Secure TCP and other profiles

**MODBUS/TCP Security (mbaps)** [70]:
- The unchanged MBAP ADU is carried inside TLS on **port 802**; port 502 stays plain. Checked in
  the text.
- TLS 1.2 or newer, with mutual authentication using X.509v3 certificates. The mandatory suite with
  an RSA key is `TLS_ECDHE_RSA_WITH_AES_128_GCM_SHA256`. Devices must be able to negotiate a 512-byte
  maximum fragment length.
- Optional server authorization by a role string held in a certificate extension
  (OID 1.3.6.1.4.1.50316.802.1). A rejected request gets **exception 01** (R-31, checked).
- Proposal: MinModbus does not implement TLS. It accepts any `Client` that is already a TLS client
  (ESP32 `WiFiClientSecure` / mbedTLS), and offers an optional, build-flag-gated
  `authorize(role, fc, address, quantity)` hook. TLS isn't realistic on Uno/Mega (general
  knowledge; the spec gives no resource figures); there a TLS-terminating gateway is the route.

**SEMI E54.9** [71]: a semiconductor-equipment object profile on Modbus/TCP. It is based on
PI-MBUS-300 Rev E and Open Modbus/TCP 1999 and adds no protocol. Not relevant to the core; at most a
later example.

## 11. What was verified and what was not

- **Checked by me against the source text:** the FC 16 and FC 23 limit conflicts (grep of [AP]);
  the parity wording, 750 µs / 1.750 ms, 256 / 513 frame limits, turnaround and timeout typical
  values, and address ranges (grep of [SL]); the CRC algorithm, by running it on the spec's own
  example (0x1241) and the standard check string; the LRC algorithm, on one frame.
- **Taken from the agents without re-checking:** all other per-FC layouts, validation orders,
  counter definitions, TCP connection rules, rebuilt state tables and the secondary-source content.
  The agents were told to cite sections and to separate facts from their own notes; spot checks
  found no fabrication, but the scrambled tables mean some of their reconstructions (especially
  state diagrams, [SL] Fig 14 and the counter flow Fig 6.1.2) are best-effort.
- **Checked by me in the current editions:**
  - FC 16 and FC 23 limits
  - the FC 43 exception form
  - the FC 21 byte-count range
  - the security spec's port 802 and exception 01 rule
- **Comparison method:** old and new texts were compared with a whitespace-insensitive word diff
  (`.work/standards/diff/`). The agents were told to confirm every change in the new full text.
- **Not done:** any build, any test against a real master or slave. The serial counter-flow diagram
  is garbled in both editions; reading it needs the original PDF.

## 12. Decisions the reference raises (for the owner)

1. Function-code tiers (section 4): which are in the first version, and which are build options.
2. Buffer default: full 256/260 or smaller with documented caps (the 2016 code used 73).
3. Broadcast set: 05, 06, 15, 16 only, or any write.
4. TCP server UI filtering: echo everything (guide-conformant) or a build option to answer only
   {0, 0xFF, own id}.
5. Client: one outstanding transaction per endpoint (proposal); retry policy; default timeouts.
6. Gateway policies: queue size, 0A/0B rules, broadcast via UI 0, cached answers.
7. RTU t1.5: enforce as far as polling allows, or detect frame end on t3.5 only. On AVR the
   HardwareSerial buffer hides byte arrival times, so a true t1.5 check isn't possible from a polled
   `Stream`.
8. Diagnostics (FC 08/11/12) as an optional module, and its RAM cost.
9. 32-bit and float helpers with selectable word order, or documentation only.
10. Whether this reference (or parts of it) moves into `docs/`, which is in git.
11. Secure TCP: out of scope, or supported as "bring your own TLS `Client`" plus an optional
    authorization hook (ESP32 only).
12. Naming in the API and docs: the current spec says client/server; the user asked for
    master/slave too. Pick one primary term.
