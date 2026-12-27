# 61 - Old versus new: serial line and TCP messaging

These are our notes on two editions each of the MODBUS over Serial Line specification and the MODBUS Messaging on TCP/IP Implementation Guide, published by the Modbus Organization (modbus.org). They belong to their publishers and are not included in this repository. Short passages are quoted and marked as quotations; everything else is in our own words.

Sources (all from the texts in `.work/standards/text/`, section numbers are those of the NEW versions):

- Serial: V1.0 (2002) -> V1.02 (Dec 20, 2006), `modbusoverserial.txt`. Document history adds "1.01 Aug 30, 2006 Minor clarifications and correction of typos" and "1.02 Dec 20, 2006 Minor clarifications and correction of typos" (history table after section 1 title page).
- TCP: V1.0a (June 4, 2004) -> V1.0b (October 24, 2006), `messagingimplementationguide.txt`. There is no revision-history table in V1.0b.

Noise ignored: running headers/footers (version string, "Modbus-IDA" -> "Modbus Organization", date), page numbers, table-of-contents page numbers, re-wrapped lines and column reordering from PDF conversion. Every change below was checked in the new full text, not only in the diff.

Bottom line: **neither new version changes any protocol behaviour.** All changes are wording clarifications, typo fixes and a corrected CRC worked example. The reference files 20, 30 and 10 stay valid for implementation; only the points marked "update" in part 2 need touching.

---

## 1. Serial line (V1.0 -> V1.02)

### 1.1 Substantive changes

| New section | Old | New | Effect (server / client / gateway) |
|---|---|---|---|
| 2.5.2.2 LRC Checking (text, new lines 814-818) | LRC "is performed on the ASCII message field contents excluding the 'colon' character that begins the message, and excluding the CRLF pair". | The LRC is now said to be computed on the bytes of the message before each byte is encoded as two ASCII hex characters. As before, the colon at the start and the CRLF pair at the end are not included. The LRC is itself encoded as two ASCII characters and placed before the CRLF. | Clarification only; resolves the old ambiguity in favour of the binary-byte reading (the one Appendix B code already used). Server, client, gateway: LRC = two's complement of the 8-bit sum of the decoded binary bytes (address + PDU), colon and CRLF excluded. No code change if the binary reading was already implemented. |
| 6.2.2 CRC Generation, worked example (frame 02 07), new lines 1961-2006 | Garbled bit trace: first XOR row `0000 0000 / 0000 0000`; move-6 row ending `1111 11100`; second-character move-2 row ending `0011 11110`. | Traces corrected: 1st-character XOR row ends `0000 0010`; move-6 row ends `1111 11110`; move-2 row ends `0011 11111`. Final line unchanged: "The CRC 16 of the frame is then: 4112". | Test-vector quality only. Frame 02 07 with CRC bytes 0x41 0x12 is unchanged; the register value is 0x1241 (consistent with the 1241 hex / low byte first statement in 6.2.2, lines 1911 and 1956). All roles: CRC algorithm unchanged. |
| 6.2.2 C listing (new lines 2043-2045) | `*puchMsgg++`, `auchCRCHi[uIndex}` (typos). | `*puchMsg++`, `auchCRCHi[uIndex]`. | Typo fix. `static char auchCRCLo[]` (signed char) still appears as written in the old text; the table values are above 0x7F, so use `unsigned char`/PROGMEM bytes. |
| 2.5.1 RTU mode, byte format (new line 489) | "The format for each byte ( 11 bits ) in RTU mode" (order differs by conversion). | "The format ( 11 bits ) for each byte in RTU mode is :" | Wording only. Still 11 bits (start, 8 data, parity or second stop, stop). |
| 2.5.2 ASCII mode, byte format (new line 681) | "( 10 bits )" placed after "for each byte". | "The format ( 10 bits ) for each byte in ASCII mode is :" | Wording only. Still 10 bits. |
| 1.5 Glossary and 6.3 Appendix E | No AWG entry. | Adds glossary entry "AWG American Wire Gauge" and an Appendix E reference note for it (Fink and Beaty, Standard Handbook for Electrical Engineers, 13th ed.). | Physical layer documentation only; no software effect. |
| Document modifications | Version 1.0 entries only. | Adds 1.01 and 1.02 "Minor clarifications and correction of typos". | None. |

Other diff hunks are header/footer noise only.

Explicitly unchanged (verified present in the new text, no diff hunk touches them):

- Timing: t1.5 = inter-character time-out, t3.5 = inter-frame delay; "recommended to use a value of 750 us ... and 1.750 ms" for baud rates above 19200 (2.5.1.1, new line 576; the micro sign is still garbled to a replacement character). Strict timers at <= 19200 baud unchanged.
- Frame size limits, address ranges (0 broadcast, 1..247 slaves, 248..255 reserved), broadcast rules (2.1, 2.2, 2.4), state diagrams (2.4.1, 2.4.2, 2.5.1.1, 2.5.2.1), turnaround/response time-out text (2.4), parity and stop bits (2.5.1, 2.5.2, 2.6.1), implementation classes (5), diagnostic counters and their diagrams (6.1.1, 6.1.2), physical layer (3), CRC/LRC algorithm descriptions: no hunks.

### 1.2 Status of the ambiguities in `20-serial-line.md` part 9

| # | Old ambiguity | Status | Evidence in new text |
|---|---|---|---|
| 1 | State diagrams (Figs 7, 8, 14, 18) scattered | Unchanged | No hunks in 2.4.1, 2.4.2, 2.5.1.1, 2.5.2.1 diagram text; conversion fragments still present. |
| 2 | Parity wording inconsistent (2.5.1/2.5.2 vs 2.6.1; class table) | Unchanged | No hunks in 2.5.1, 2.5.2, 2.6.1, 5. |
| 3 | "3.5 char / 4.5 char" label near frame end (Fig 13) | Unchanged | New lines 551-557 still show "3.5 char ... 4.5 char" with no explanation. |
| 4 | t1.5 "should be discarded" vs timers "must be strictly respected" | Unchanged | No hunk in 2.5.1.1. |
| 5 | Garbled "750?s" | Unchanged (still garbled in the converted text) | New line 576: "750<U+FFFD>s ... 1.750ms". Meaning unambiguous: 750 us and 1.750 ms. |
| 6 | Broadcast: only "necessarily writing commands" | Unchanged | No hunk in 2.1/2.4. |
| 7 | LRC "message field contents" vs binary bytes | **Fixed** | 2.5.2.2 now says "bytes of the message, before the encoding of each byte in the two ASCII characters ..." (quoted in 1.1). Update `20-serial-line.md` item 7 and the LRC wording. |
| 8 | CRC worked example garbled; "4112" order | **Partly fixed**: three trace rows corrected; "4112" is still printed with no statement of order. Transmit order (low byte 0x41 first, then 0x12) is an inference from 6.2.2 ("1241 hex", "1st byte transmitted is the least significant one"). Still unverified against a computed CRC here. |
| 9 | CRC C listing typos | **Fixed** for `*puchMsg++` and `auchCRCHi[uIndex]`; `static char auchCRCLo[]` still unchanged in the table declaration area (not touched by the diff; use unsigned). |
| 10 | Counter table columns scrambled, "0xOE" | Unchanged | No hunk in 6.1.1. |
| 11 | Counter diagram (6.1.2) garbled | Unchanged | No hunk in 6.1.2 (page header lines only). |
| 12 | Class table (5) columns merged | Unchanged | No hunk in 5. |
| 13 | Visual diagnosis table (3.7) scrambled | Unchanged | No hunk. |
| 14 | Items not in the document (function codes, delimiter-change, response time-out value, DE timing, TCP mapping) | Unchanged | Nothing added. |
| 15 | Appendix lettering jumps (A, B, E) | Unchanged | Same headings in new TOC and body ("6.3 Appendix E - References"). |

---

## 2. TCP messaging (V1.0a -> V1.0b)

### 2.1 Substantive changes

| New section | Old | New | Effect (server / client / gateway) |
|---|---|---|---|
| 3.1.3 MBAP Header description, Unit Identifier bullet (new lines 261-265) | "to communicate to a MODBUS or a MODBUS+ serial line slave through a gateway" | "to communicate to a MODBUS+ or a MODBUS serial line slave through a gateway" | Word order only. Unit Identifier is still set by the client in the request and returned unchanged by the server. No effect. |
| 3.1.3, port sentence (new line 267) | "All MODBUS/TCP ADU are sent via TCP on registered port 502." | "... sent via TCP to registered port 502." | Wording only. Port 502 unchanged (also 4.2.1: "The listening TCP port 502 is reserved for MODBUS communications"). |
| 4.4.1.2 Build MODBUS request, Unit Identifier bullet (new lines 1180-1186) | "addressing a device on a MODBUS or MODBUS+ serial line sub-network" | "... on a MODBUS+ or MODBUS serial line sub-network" | Word order only. Unit id still carries the slave address when a gateway is addressed. |
| Section 4 intro text (new, 4.1 area) | "this module actives a local action" | "activates" | Typo fix. |
| 5.4.1 / 5.4.3 class and method descriptions (new lines ~1983-2125) | `m_InitServerFunctions`, `m_Reset`, `m_ServerReceivingMessage` and `m_MODBUSConfirmation`/`m_MODBUSIndication` descriptions interleaved or with mixed return types in the converted text. | Same methods, text re-ordered and the descriptions of `m_MODBUSConfirmation` ("Receiving incoming Response ... could be by reference, by Message Queue, Remote procedure Call") and `m_MODBUSIndication` ("reading incoming MODBUS Query and calling the Server") now separate cleanly; `m_GetMemoryConnexion` description re-attached to its signature. | Conversion/layout correction of the example class description only. No behaviour change; the class model is informative. |
| 5.2 Implementation class diagram | Figure 22 caption displaced on the page. | Caption placement fixed. | None. |
| Contents | 5.4.4 Connexion Management class on page 44. | Page 45. | None. |

Other hunks are header/footer noise (date, version string, organisation name).

Explicitly unchanged (verified: no hunk touches them): MBAP field list and sizes (3.1.3), Protocol Identifier = 0, Length definition, Unit Identifier 0xFF/0 rules for gateway-less servers, broadcast, maximum ADU or Length (never stated), connection management rules (4.2.1, 4.2.2), access control (4.2.3), keep-alive and TCP layer parameters (4.3.2), number of concurrent transactions (NumberMaxOfTransaction, 4.4.1.2/4.4.2.1), client time-out text (4.4.1.4), client and server state diagrams (4.4.1, 4.4.2), exception table including 0x0A and 0x0B (4.4.2.5), activity diagrams.

### 2.2 Status of the ambiguities in `30-tcp-messaging.md` section 10

| # | Old ambiguity | Status | Evidence in new text |
|---|---|---|---|
| 1 | MBAP table 3.1.3 scrambled | Unchanged | No hunk in the table; still resolved via bullets and 4.4.1.2 example. |
| 2 | Worked example (4.4.1.2) values out of order | Unchanged | Only the page-footer date next to the example table changed; values, including Unit Identifier 0xFF in the example, are the same. |
| 3 | Exception code table (4.4.2.5) scrambled; 0A/0B names inferred | Unchanged | No hunk. |
| 4 | Figures' text extraction, class diagram figures absent | Unchanged | Only the Fig. 22 caption position changed. |
| 5 | Unspecified items (max ADU/Length, ordering of pipelined responses, client behaviour on PI/Length/UID mismatch, multiple ADUs per segment, default time-out/retries/TI reuse and wrap, gateway broadcast and 0A/0B rules, idle time-out, who closes, non-0xFF/0 UID handling) | Unchanged, none addressed | No new text on any of these. |
| 6 | Inconsistent parameter names ("NumberMaxOfSeverTransaction", "Figure 39", "MPAB") | Unchanged | No hunk. |
| 7 | Source not valid UTF-8 | Unchanged | New text is also not valid UTF-8 (legacy bullet characters); also an artifact `http://www.ModbusA.org` appears in the new Figure 9 footer, noise only. |
| 8 | Dated reference to Application Protocol V1.1a | Unchanged | Reference list (1.3) not touched by the diff. |

---

## 3. Unresolved

1. Serial counter table and counter diagrams (6.1.1, 6.1.2) are still garbled; the "255 characters" limit and CPT4..CPT7 increment placement remain unrecoverable from text. Needs the original PDF.
2. Serial state diagrams (Figs 7, 8, 14, 18) remain reconstructions.
3. CRC example result "4112": the order (transmit vs register) is still not stated explicitly; the 02 07 frame has not been recomputed here.
4. Serial: no response time-out value, no broadcast function list, no t1.5/t3.5 formula in text above 19200 beyond the fixed 750 us / 1.750 ms; parity wording inconsistency between 2.5 and 2.6.1 remains.
5. TCP: every item in old section 10 point 5 remains open (max Length, mismatch handling, pipelining order, gateway 0A/0B conditions, time-outs, UID handling for non-gateway servers). Use the Application Protocol reference (`10-application-protocol.md`) for the 253-byte PDU limit and apply it by derivation, flagged as not stated in this guide.
6. Neither new version adds any text on RTU-over-TCP, ASCII-over-TCP or gateway behaviour for serial side timing; gateway design remains a local decision.
7. Whether other revisions published after these (for example later V1.1 serial editions) differ was not examined; only the two pairs in `.work/standards/` were compared.
