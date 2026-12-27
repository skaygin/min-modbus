# MODBUS Messaging on TCP/IP Implementation Guide V1.0a - implementer's reference

These are our notes on the MODBUS Messaging on TCP/IP Implementation Guide, published by the Modbus Organization (modbus.org). It belongs to its publisher and is not included in this repository. Short passages are quoted and marked as quotations; everything else is in our own words.

Source: `.work/standards/text/Modbus_Messaging_Implementation_Guide_V1_0a.txt` (Modbus-IDA, June 4, 2004, 46 pages). Section numbers below are the guide's own. "Fact" sections cite the source; section 9 is MinModbus notes (not from the source); section 10 lists ambiguities.

Normative wording is quoted as the source uses it (shall / must / should / may / recommended / advised). Where the source only describes, it is marked "(descriptive)". The guide is itself largely informative: its sections 5.x are explicitly an example ("Informative Note: The messaging service implementation is the responsibility of the User", 5).

Terminology (1.2): Request = message sent by client; Indication = request as received by server; Response = message sent by server; Confirmation = response as received by client.

---

## 1. MBAP header and TCP ADU

### 1.1 ADU layout (3.1.2, Fig. 3)
TCP ADU = MBAP header (7 bytes) + PDU (function code + data). The "slave address" of serial ADUs is replaced by the Unit Identifier inside the MBAP header; there is no error-check field (the guide cites TCP/Ethernet CRC-32 plus length rules, 3.1.2). All fields big-endian (3.1.3 Remark). "The header is 7 bytes long" (3.1.3).

### 1.2 Fields (3.1.3, 4.4.1.2, 4.4.2.5)

| Offset | Field | Size | Set by client (request) | Server (response) |
|---|---|---|---|---|
| 0 | Transaction Identifier | 2 B | Initialised by client | Recopied by server from the received request |
| 2 | Protocol Identifier | 2 B | Initialised by client; 0 = MODBUS protocol | Recopied from request (4.4.2.5 says "set to 0x0000 ... as it was given within the received request") |
| 4 | Length | 2 B | Initialised by client; "byte count of the following fields, including the Unit Identifier and data fields" | Initialised by server (response length) |
| 6 | Unit Identifier | 1 B | Initialised by client | Recopied by server from the received request |

Offsets are my arithmetic from the sizes. Note the 3.1.3 table is garbled in conversion (see section 10): it prints "Unit Identifier 2 Bytes ... Length 1 Byte" mixed up, but the text list after it and the worked example (4.4.1.2) make clear: TI 2, PI 2, Length 2, UI 1.

Field semantics (3.1.3):
- Transaction Identifier: "used for transaction pairing, the MODBUS server copies in the response the transaction identifier of the request."
- Protocol Identifier: "used for intra-system multiplexing. The MODBUS protocol is identified by the value 0."
- Length: byte count of the following fields, including Unit Identifier and data. Server computes it as "the size of the MODBUS PDU plus the Unit Identifier byte" (4.4.2.5). So Length = 1 + PDU length. Length lets the recipient find message boundaries even when a message is split over several packets (3.1.2).
- Unit Identifier: "intra-system routing purpose"; typically used to reach a MODBUS or MODBUS+ serial slave through a gateway. "This field is set by the MODBUS Client in the request and must be returned with the same value in the response by the server" (3.1.3).

Port: "All MODBUS/TCP ADU are sent via TCP on registered port 502." (3.1.3)

### 1.3 Maximum ADU
The guide does not state a maximum ADU or maximum Length value as a rule. The only related statements:
- 4.3.2 (SO-RCVBUF example): "a MODBUS request needs a maximum of 256 bytes + the MBAP header size", with an example MSS of 300 bytes. This implies PDU/ADU limits around 256 + 7 but the text does not define the PDU max (253 is defined in the Application Protocol Specification [1], not here). Do not derive a hard limit from this guide alone.
- Length field is 2 bytes, so the representable range is 0..65535, but no valid range is stated.

### 1.4 Example request (4.4.1.2): read register #5 (FC 03)
Conversion-garbled in the source; reconstructed from field sizes:

| Field | Size | Example value |
|---|---|---|
| Transaction Identifier Hi | 1 | 0x15 |
| Transaction Identifier Lo | 1 | 0x01 |
| Protocol Identifier | 2 | 0x0000 |
| Length | 2 | 0x0006 |
| Unit Identifier | 1 | 0xFF |
| Function code | 1 | 0x03 |
| Starting Address | 2 | 0x0004 |
| Quantity of Registers | 2 | 0x0001 |

Length 0x0006 = unit id (1) + FC (1) + 2 + 2, consistent with the Length definition. (The raw text shows values in scrambled column order, e.g. "0x0000 / 0x0006"; the assignment above follows the field order and sizes. Address 4 for "register #5" implies 0-based addressing; the guide does not comment.)

### 1.5 One ADU per TCP frame (4.2.1.1 rule 6)
"A TCP frame must transport only one MODBUS ADU. It is advised against sending multiple MODBUS requests or responses on the same TCP PDU." Message boundaries are still recovered with the Length field because a message may be split across packets (3.1.2). The guide does not say how a receiver should behave if it nevertheless gets several ADUs in one segment, or a partial one (see section 10).

---

## 2. Unit Identifier

### 2.1 Meaning (3.1.2, 3.1.3, 4.4.1.2)
- Replaces the serial slave address. "Used to communicate via devices such as bridges, routers and gateways that use a single IP address to support multiple independent MODBUS end units." (3.1.2)
- Serial slave addresses: "assigned from 1 to 247 (decimal). Address 0 is used as broadcast address." (4.4.1.2)

### 2.2 Plain TCP server (no serial behind it) - client side (4.4.1.2)
- "On TCP/IP, the MODBUS server is addressed using its IP address; therefore, the MODBUS Unit Identifier is useless. The value 0xFF has to be used."
- Recommendation: when addressing a server directly connected to TCP/IP, "it's recommended not using a significant MODBUS slave address" in the Unit Identifier. Rationale given: if the IP is later reassigned to a gateway, a significant address could be mis-routed; "Using a non-significant slave address, the gateway will simply discard the MODBUS PDU with no trouble. 0xFF is recommended".
- Remark: "The value 0 is also accepted to communicate directly to a MODBUS/TCP device."

### 2.3 Gateway to serial line (4.4.1.2, 4.4.1.3)
- If the server is on a MODBUS/MODBUS+ serial sub-network reached via bridge/gateway, the Unit Identifier is needed to name the slave on the sub-network behind the bridge or gateway: the destination IP address identifies only the bridge, which uses the Unit Identifier to pass the request to the right slave. The Unit Identifier carries the MODBUS slave address of the remote device.
- In responses via a gateway, "the Unit Identifier (value != 0xFF) identifies the remote MODBUS server which has originally sent the response." (4.4.1.3)
- A gateway receiving a request with a non-significant unit id (0xFF) "will simply discard the MODBUS PDU" (4.4.1.2, rationale text). The guide does not give a complete mapping table for gateway behaviour.

### 2.4 Server side (4.4.2.2, 4.4.2.5)
- Server stores the Unit Identifier from the indication in the transaction context and copies it unchanged in the response.
- The guide does NOT say a plain TCP server must check or filter the Unit Identifier on indications (the checks in 4.4.2.2 involve only the Protocol Identifier, transaction availability, and function code). A server that ignores the value is consistent with 4.4.1.3 ("not significant (value 0xFF) and must be discarded" - for the client when checking a response).

### 2.5 Broadcast via gateway
The guide mentions only that serial address 0 is the serial broadcast address (4.4.1.2). It says nothing about how a gateway handles a TCP request with Unit Identifier 0 (broadcast to serial, response or none, timing). Remark 4.4.1.2 says only that 0 is also accepted for direct TCP devices. Not specified; see section 10.

---

## 3. Architecture

### 3.1 Roles (1.2, 3.1.1, 4, 4.1)
- Client/Server model; four message types (Request, Indication, Response, Confirmation).
- System may include TCP/IP clients and servers, and interconnection devices (bridge, router, gateway) between TCP/IP and a serial sub-network with serial clients and servers (3.1.1, Fig. 1).
- Figures 10 and 14 show a "Client TCP/IP gateway" (serial client reaching TCP servers) and "Server TCP/IP gateway" (TCP client reaching serial servers). Figure content is text-extracted and sparse; the guide does not describe the gateway's internal design in prose.
- "Some devices may only provide the server or the client component." (4)
- "The MODBUS/TCP to MODBUS serial line gateway is in charge of ensuring compatibility between these two behaviors" (serial: one outstanding request; TCP: several) (4.4.1.2).

### 3.2 Component architecture (4.1, Fig. 4)
Layers/components:
- User application (outside the spec).
- Communication Application Layer: MODBUS Client (+ Client Interface/API, which is not specified: "not part of this Specification, although an example is described"), MODBUS Server (+ Backend Interface, "not defined in this Specification").
- TCP Management layer: Connection Management, Access Control. (Fig. 4 labels: "TCP Management", "Connection Management", "Access Ctl", plus "Resource Management & Flow Control", "Stack parameterization".)
- TCP/IP stack.

Backend interface (4.1): four areas - discrete inputs (single bit, read-only), coils (single bit, read-write), input registers (16-bit, read-only), holding/"output" registers (16-bit, read-write); a mapping between this interface and application data is "a local issue". The data model may be separate blocks or a single block (Fig. 5/6).

Server (4.1): waits for requests on port 502, processes them, builds responses.

Resource management and flow control (4.1): "data flow control mechanism is provided in all layers"; based on TCP flow control plus data-link and user-application level control (descriptive).

Access control (4.1, 4.2.3): see section 4.6.

Section 5 gives an example object model (Configuration layer, TCP management, Communication application layer, interface classes). Stated assumptions of that example: "Static memory management; Synchronous treatment of the server; One task to process the receptions on all sockets." (5.1). Classes: CConnexionMngt, CItemConnexion, CTCPConnexion, CMBAP, CStackTCP_IP, CMODBUSServer, CMODBUSClient, CTransaction (TransactionId, TimeSnapShot, IsTransactionTimeOut()), CInterface* (5.1.x, 5.4). Informative only.

---

## 4. TCP connection management

### 4.1 Port (4.1, 4.2.1.2)
- "The listening TCP port 502 is reserved for MODBUS communications. It is mandatory to listen by default on that port." (4.1)
- Other ports may be used in some markets; "highly recommended" that clients and servers let the user parameterise the port. Even then "TCP server port 502 must still be available in addition to any application specific ports." (4.1)
- "The MODBUS messaging service must provide a listening socket on Port 502" (4.2.1.2). A client "must open a new client connection with a remote Port 502"; "The local port must be higher than 1024 and different for each client connection." (4.2.1.2, Fig. 8)

### 4.2 Explicit vs automatic management (4.1, 4.2.1.1)
- Explicit: user application manages all TCP connections (active/passive establishment, ending) via BSD sockets; "total flexibility" but needs TCP knowledge; a limit on client and server connections "has to be configured" per device capability.
- Automatic: TCP management hidden from the user application, which only sends/receives MODBUS messages; a connection is established "at the first packet received from a remote client or from the local user application" and closed "if a termination arrived from the network or decided locally".
- Implementation rule 1: "Without explicit user requirement, it is recommended to implement the automatic TCP connection management."

### 4.3 Implementation rules (4.2.1.1)
1. Automatic management recommended (above).
2. Recommended to keep connections open, not open/close per transaction. "The MODBUS client must be capable of accepting a close request from the server and closing the connection. The connection can be reopened when required."
3. Recommended for a client to open a minimum number of connections to a given server (same IP); "One connection per application could be a good choice."
4. "Several MODBUS transactions can be activated simultaneously on the same TCP Connection." If so, the transaction identifier "must be used to uniquely identify the matching requests and responses."
5. Bidirectional peers (each both client and server): "it is necessary to open separate connections for the client data flow and for the server data flow."
6. One ADU per TCP frame (1.5 above).

### 4.4 Number of connections (4.2.1.1)
"The definition of the number of TCP client and server connections is not on the scope of this document (value n)." No numeric minimum or maximum is given. Config example fields: NbConnectionSupported, NbLocalConnection, NbRemoteConnection (5.1.2, 5.4.4).

### 4.5 When the connection limit is reached (4.2.1.1, 4.2.1.2, Fig. 7)
- Automatic management: "a mechanism must be implemented in case of exceeding the number of authorized connection. In such a case we recommend to close the oldest unused connection." (4.2.1.1); repeated in 4.2.1.2.
- Two-pool scheme (descriptive of the module's behaviour; wording "will maintain"):
  - Priority pool: connections never closed on local initiative; each slot tied to a specific ("marked") remote IP; any new connection from a marked device "must be accepted", taken from this pool; a per-remote-device maximum must be configured so one device cannot consume the whole pool.
  - Non-priority pool: connections of non-marked devices; when no connection is free, "close the oldest connection" on a new request from a non-marked device.
  - Pool sizes: may optionally be configurable, or fixed at design time.

### 4.6 Access control (4.1, 4.2.3, Fig. 7)
- Checks every new connection against a user-supplied list of authorised/forbidden remote IP addresses. "By default, on security mode, the IP addresses not configured by the user are forbidden." A connection from an unknown address "is closed" (4.2.3); Fig. 7 shows "Connection_refused" for a forbidden IP.
- Optional: "may be implemented if required" (4.1). Config example has authorized and forbidden IP lists (5.1.2).

### 4.7 Data transfer and closing (4.2.1.2)
- A request must be sent on an already open connection, looked up by remote IP; with several connections to the same remote, choose by e.g. oldest or first. "The connection has to maintain open during all the MODBUS communications."
- A client may start several transactions without waiting for earlier ones (Fig. 9 example: 3 requests sent back-to-back, then responses, then client closes).
- Closing: "When the MODBUS communications are ended between a Client and a Server, the client has to initiate a connection closing." (4.2.1.2). (Note: tension with rule 2 above recommending keeping the connection open; the guide does not define when communications are "ended".)

### 4.8 Pipelining and matching (4.2.1.1 rule 4, 4.4.1.2, 4.4.1.3, 4.4.2.1)
- Multiple outstanding transactions per connection allowed; matching is by Transaction Identifier, which "at a time, on a TCP connection ... must be unique" (4.4.1.2).
- Client limit: "NumberMaxOfClientTransaction", a client feature to be documented, value 1 to 16 depending on device (4.4.1.2).
- Server limit: "NumberMaxOfSeverTransaction" (sic; also called "NumberMaxOfTransaction" in 4.4.2.1/4.4.2.2), value 1 to 16, must be described as a server feature; affects response time (4.4.2.1).
- The response must be sent on the connection memorised in the server transaction context; the guide does not state whether responses must be in request order (see section 10).

### 4.9 Operating modes / half-open connections (4.2.2; assumes keep-alive enabled on both ends)

| Situation | Behaviour per guide |
|---|---|
| Cable break (server side), idle | Not seen if shorter than keep-alive timer; if longer, error is returned to TCP management, which can reset the connection (4.2.2.1) |
| Cable break, packets sent before/after | TCP retransmission (Jacobson, Karn, exponential backoff) activates; may reset the connection before keep-alive expires (4.2.2.1) |
| Server crash+reboot, no traffic | Connection half-open on client side, seen as open until keep-alive expires, then error to TCP management (4.2.2.2) |
| Server crash+reboot, client sends | Server stack gets data on a nonexistent connection and sends Reset, closing the client side (4.2.2.2) |
| Client crash+reboot, no traffic | Half-open on server side until keep-alive expires, then error (4.2.2.3) |
| Rebooted client reconnects with same 4-tuple | Opening fails at TCP level after connection-establishment timeout (75 s on most Berkeley implementations); "advised to ensure that different source port numbers than the previous one are used for a connection opening after a reboot on the client side" (4.2.2.3) |
| Rebooted client reconnects from a different source port | Connection opens. If the server accepts only one connection per remote client IP, "it can close the old half-opened connection and use the new one". If it supports several per IP, both stay until keep-alive expiry returns an error, then the old one can be reset (4.2.2.3) |

---

## 5. CLIENT behaviour (4.4.1)

### 5.1 Events (4.4.1.1, Fig. 11)
A client handles three events: (a) request demand from the user application; (b) response from TCP management; (c) response-timer expiry (retry or negative confirmation). "These retries are initiated by the MODBUS client, some other retries can also be done by the TCP layer."

### 5.2 Client activity states (Fig. 11, text-extracted; reconstructed)

| State / event | Action | Next |
|---|---|---|
| Idle/Wait + request from user | Build MODBUS request; send to TCP management | If send OK: set waiting-response timer, Wait. If send not OK: negative confirmation to user (per 4.4.1.1 text, TCP errors are returned by lower layer) |
| Wait + response from TCP mgt | Find pending transaction -> Process confirmation | Confirmation OK: positive confirmation to user. Confirmation error: negative confirmation to user (see 5.4) |
| Wait + response timer expires | Find pending transaction | Retries number not reached: re-send request. Retries number reached: negative confirmation to user |

The diagram's edge labels were jumbled in conversion; the table above is my reading and the retry loop target ("re-send request") is inferred from the text "A new retry can be sent on the network or a negative confirmation can be sent". The guide does not specify the retry count or whether a retry reuses the same transaction id.

### 5.3 Building a request (4.4.1.2, Fig. 12)
1. Instantiate a transaction (memorise what is needed to bind the response to the request and to confirm to the user). If no transaction available: negative confirmation to the user (Fig. 12).
2. Initialise transaction; encode request PDU per the Application Protocol Spec [1]; encode MBAP header (all fields filled).
3. Send ADU plus destination IP address to TCP management, which finds the right socket.

Transaction Identifier use (4.4.1.2): unique per connection at any time; may be a simple incrementing counter ("TCP sequence number"), or an index/pointer to a transaction context holding remote server and pending request.

### 5.4 Processing a response / confirmation (4.4.1.3, Fig. 13)
Ordered checks:

| # | Check | If fail |
|---|---|---|
| 1 | Transaction Identifier refers to a pending transaction on that connection | "the response must be discarded" |
| 2 | Protocol Identifier == 0x0000 ("must be 0x0000") | Fig. 13: [Other_protocol] branch; the text does not state the outcome. The figure's branches are "Modbus_protocol" -> analyse PDU and "Other_protocol" -> (graph arrows ambiguous; appears to lead to negative confirmation). Unclear, see section 10 |
| 3 | Length "gives the size of the MODBUS response" | Not stated what to do on mismatch |
| 4 | Unit Identifier: direct TCP server -> value 0xFF, "not significant ... and must be discarded". Via gateway -> value != 0xFF identifies the originating serial slave | The text does not say the client must compare the unit id with the request's; only describes meaning |
| 5 | Function code in response == function code of request, and response format correct | Positive confirmation |
| 5b | Function code == request FC + 0x80 (exception) | "the MODBUS exception response is given to the user application as a Positive Confirmation" |
| 5c | Function code differs from request (unexpected), or format incorrect | Negative confirmation |

Remark: "A positive confirmation is a confirmation that the command was received and responded to by the server. It does not imply that the server was able to successfully act on the command" (failure indicated by exception).

Fig. 13 ordering: find pending transaction -> (none: discard) / (found: bind transaction, analyse MBAP header -> protocol OK: analyse PDU -> OK: extract response, send positive; exception: process exception, send positive; incorrect: send negative).

### 5.5 Timeouts and retries (4.4.1.4)
- "There is deliberately NO specification of required response time for a transaction over MODBUS/TCP." Range cited: sub-millisecond I/O scanners to multi-second radio links.
- Client timeout "must take into account the expected transport delays" (ms on switched Ethernet, hundreds of ms on WAN).
- "any 'timeout' time used at a client to initiate an application retry should be larger than the expected maximum 'reasonable' response time" - otherwise risk of congestion at target/network ("should always be avoided").
- Non-time-critical applications "can often leave timeout values to the normal TCP defaults", reporting failure after several seconds.
- No default timeout or retry count is given.

---

## 6. SERVER behaviour (4.4.2)

### 6.1 Role and options (4.4.2, 4.4.2.1, 4.4.2.3)
Maps application objects to readable/writable MODBUS objects and exposes services. Services may be processed locally (compact/mono-thread devices access data directly, no Backend), or via the Backend interface to the user application (multi-thread / multi-processor). Design depends on access kind (simple attributes vs. services) and interaction kind (synchronous vs asynchronous). Backend may use gateway or proxy patterns with caching (4.4.2.4) - descriptive.

### 6.2 Indication processing ("MODBUS PDU Checking", 4.4.2.2, Fig. 16)

| Step | Condition | Outcome |
|---|---|---|
| 1. Parse MBAP header | Error on MBAP | "MB Indication discarded" (no response) |
| 2. Protocol Identifier check | != 0x00 | "the indication is simply discarded" |
| 2b. | == 0x00 | Instantiate a MODBUS transaction |
| 3. Transaction availability | None available (limit NumberMaxOfTransaction reached) | Build exception response, code 06 (Server Busy) |
| 3b. | Available | Memorise: TCP connection id, Transaction ID, Unit ID |
| 4. Function code check | Invalid / not supported | Exception response code 01 (Illegal Function) |
| 4b. | Accepted | Go to "MODBUS Service processing" |
| 5. Service processing | Local or via Backend | OK: build response; not OK: build exception response; Backend may complete asynchronously (Fig. 15/17) |

Figure 16 shows "[Error on MB PDU] -> MB Transaction refused" after parsing the PDU, and "MB Transaction refused" leading to exception building per Fig. 15. What exactly the MBAP checks cover beyond Protocol Identifier is NOT stated: the guide does not say the server must validate Length against the number of bytes received, the unit id, or maximum size. See section 10.

### 6.3 Response building (4.4.2.5)
- Positive: response FC = request FC.
- Exception: response FC = request FC + 0x80, followed by an exception code.
- MBAP of response: Transaction ID = that of the request (from transaction context); Protocol ID = 0x0000; Length = PDU size + 1 (Unit Identifier byte); Unit Identifier copied unchanged from the request.
- Send on the TCP connection stored in the transaction context; then free the transaction context.

### 6.4 Exception codes listed (4.4.2.5)
The table is column-scrambled by conversion. Reconstructed by code order (names and comment strings are in the source; assignment is by sequence):

| Code | Name (source) | Meaning (in our words) |
|---|---|---|
| 01 | Illegal Function Code | The server does not know the function code. |
| 02 | Illegal Data Address | Depends on the request. |
| 03 | Illegal Data Value | Depends on the request. |
| 04 | Server Failure | The server failed while executing the request. |
| 05 | Acknowledge | The request is accepted but takes a long time, so the server confirms only that it received it. |
| 06 | Server Busy | The server could not accept the request. Whether and when to send it again is for the client application to decide. |
| 0A | Gateway problem | No gateway path is available. |
| 0B | Gateway problem | The target device did not answer; the gateway produces this exception. |

Pairing of 0A/0B comment strings follows the list order in the source; the two "Gateway problem" names and the two comments are the only items there, so 0A = paths not available, 0B = target failed to respond (consistent with the sequence; the source row alignment is damaged).

When used: 06 when the server has no free transaction (4.4.2.2); 01 for an invalid function code (4.4.2.2); 02/03/04/05 are "dependent on the request"/processing and are not tied to specific MBAP-level conditions in this guide. 0A and 0B are listed only in the table: "The gateway generates this exception" (0B). This guide does not describe the gateway's procedure for when to issue 0A versus 0B (timeouts, serial-line error handling, etc.).

---

## 7. TCP/IP stack parameterisation (4.3)

| Parameter | Guide text | Strength / value |
|---|---|---|
| SO_RCVBUF / SO_SNDBUF | High-water marks; adjust for flow control. Receive buffer size = max advertised window. Increase for performance but keep smaller than internal driver resources so the TCP window closes before drivers are exhausted | Example: MSS 300 bytes (256 + MBAP), 3 frames buffering -> 900 bytes (4.3.2). Example only |
| TCP_NODELAY | Disables Nagle; to send small amounts directly for better real-time behaviour | "it is recommended to force the TCP-NODELAY option ... on client and server connections" |
| SO_REUSEADDR | Avoids TIME_WAIT (2 MSL) blocking re-use of the local port after the server closes a client-initiated connection | "recommended specifying the SO-REUSEADDR option for each client and server connection" |
| SO_KEEPALIVE | Polls the peer to detect crash/reboot | "recommended to enable the KEEPALIVE option on both client and server connection". Caveat: can drop good connections on transient failures; wastes bandwidth if timer too short |
| Connection establishment timeout | Berkeley default 75 s | "should be adapted to the real time constraint of the application" |
| Keep-alive parameters (defaults quoted) | Idle time 2 hours; probe every 75 s after the first; max 8 probes; then TCP signals an error to the application, which can decide to close | Defaults, not requirements |
| RTT/RTO | Dynamic estimation; default RTT 3 s if no estimate within 3 s; exponential backoff doubles RTO with an upper limit of 64 s; max retransmissions / abort interval configurable on some stacks | - |
| Algorithms | Jacobson RTO estimation, Karn's algorithm, exponential backoff, fast retransmit (after 3 duplicate ACKs, "advised") | "The use of these algorithms is recommended for a MODBUS implementation." |
| IP layer (4.3.3) | Local IP, Subnet Mask, Default Gateway must be configured; gateway on same subnet; "The value 0.0.0.0 is forbidden"; if no gateway, set to 127.0.0.1 or the local IP. IP fragmentation not required by MODBUS messaging | "shall be configured with a local IP Address and with a Subnet Mask and a Default Gateway (different from 0.0.0.0)" |

BSD socket call sequence (4.3.1, Fig. 9): server socket/bind(502)/listen/accept/recv/send/close; client socket/bind/connect/send.../recv.../close. Fig. 9 example: client sends 3 requests without waiting, receives the 3 responses, then closes (FIN handshake).

---

## 8. Diagrams as tables

### 8.1 TCP connection management (Fig. 7; text jumbled, reconstructed)

Client side:

| State | Event/guard | Action -> next |
|---|---|---|
| Idle | Request to a remote device, connections < n | Connection_establishment |
| Idle | Request to a remote device, connections == n | Oldest_unused_connection_closed, then Connection_establishment |
| Connection_establishment | Connection OK | Active_Connection -> network_transmission |
| Connection_establishment | Connection NOK | back to Idle/error (arrow ambiguous) |

Server side (event on a socket, in Wait):

| Event | Guard | Action |
|---|---|---|
| Data | - | Request_treatment |
| Connection request | access ctl on, IP forbidden | Connection_refused |
| Connection request | access ctl on and IP authorised, or no access ctl | Check count: < n connections -> Connection_accepted; n connections -> Oldest_unused_no_prioritary_connection_closed, then Connection_accepted |
| Connection_accepted | - | Connection_established |

### 8.2 Client activity (Fig. 11), request building (Fig. 12), confirmation (Fig. 13): see 5.2-5.4.

### 8.3 Server activity (Fig. 15, reconstructed)

| State | Event | Action |
|---|---|---|
| Idle | Server init | -> Wait |
| Wait | MODBUS indication from TCP Mgt | MODBUS_PDU_Checking |
| PDU checking | Indication discarded | -> Wait |
| PDU checking | Transaction refused | Build MODBUS exception |
| PDU checking | Transaction accepted | MODBUS_Service_Processing |
| Service processing | Needs user application | Invoke Backend interface (async); on "Response from user application" -> Response processing |
| Service processing / Response processing | Processing OK | Build response |
| Service processing / Response processing | Processing not OK | Build exception |
| Response or exception built | OK | Send to TCP_Mgt, release server transaction -> Wait |

### 8.4 Server PDU checking (Fig. 16) and service processing (Fig. 17): see 6.2 and above.

### 8.5 Sequence diagrams (5.3, Figs. 23, 24; diagram bodies not in text)
Client: user m_Read -> Client allocates CTransaction -> m_MODBUSRequest to TCP management -> open connection if not established -> send -> on socket event, read MBAP, find connection object, m_MODBUSConfirmation to client -> client writes data to user app, frees the transaction.
Server: socket event -> if connection request, allocate connection object + buffers (m_GetObjectConnexion), check access control (m_AcceptConnexion); else read full query (m_ReceiveData), analyse MBAP (m_IsMdbHeaderCorrect), pass whole frame to server (m_MODBUSIndication) -> build response or exception -> m_MODBUSResponse -> m_SendData.

---

## 9. Implementation notes for MinModbus (mine, not from the source)

These are suggestions for the owner to accept or reject; none is a decision.

1. **Framing a stream.** TCP gives bytes, not frames. Read the 7 header bytes, then use Length to read exactly Length-1 more bytes (Length counts UI + PDU). The guide only says an ADU may be split across packets (3.1.2) and advises one ADU per segment (4.2.1.1 rule 6), so a receiver should still tolerate both partial reads and (defensively) back-to-back ADUs. A non-blocking state machine with a small per-connection header buffer fits the no-heap rule; no timeout rule for an incomplete ADU is given by the guide, so choose one (and document the choice).
2. **Length bound.** The guide does not state the maximum Length. Take the PDU maximum from the Application Protocol Specification (sibling reference) and drop/close on a Length that would overflow the static buffer. The guide has no rule for this; it is a local decision. Discarding with no response matches "MBAP error -> indication discarded" (4.4.2.2, Fig. 16).
3. **Server checks, minimal set from the guide:** Protocol Identifier == 0 (else discard silently); transaction available (else exception 06); function code supported (else exception 01); then normal service processing. Copy TI and UI into the response; Length = PDU + 1; PI = 0. Unit Identifier: a plain server should echo it and not filter on it (guide silent on filtering); consider a build option for "respond only to unit id in {0, 0xFF, my id}" and weigh the flash cost.
4. **No-heap client, one outstanding transaction.** Guide allows NumberMaxOfClientTransaction = 1..16 and says it must be documented as a client feature (4.4.1.2); 1 is within the range. State per client connection: current TI, expected FC, expected UI (for gateway use), deadline, retry counter, pointer to user result buffer. TI as an incrementing counter (4.4.1.2 first option) is the cheapest. On a response whose TI does not match: discard (4.4.1.3). Exception responses: report as a completed (positive) confirmation carrying the exception code, distinct from transport/format errors (negative). Do not retry on an exception response automatically (guide: 06 means the client decides if/when to resend, 4.4.2.5).
5. **Client response checks to implement** (4.4.1.3): TI matches pending; PI == 0; Length consistent with received bytes and with the PDU the FC implies; FC equals request FC or request FC | 0x80; PDU format valid (byte count etc.). For direct TCP servers, do not require UI to equal what was sent (guide says it is not significant and discarded); for gateway clients, expose it. A stricter client could require UI echo (the guide says the server "must" return it unchanged, 3.1.3) but the guide does not tell the client to enforce it.
6. **Timeout/retry.** Guide gives no number. Provide configurable response timeout (default several times the expected RTT) and retry count (default 0 on a stream transport is reasonable because TCP already retransmits; guide only notes TCP-layer retries exist separately, 4.4.1.1). If a late response arrives after the timeout and the TI has been reused or retired, it is discarded by rule 1 of 5.4. Prefer not to reuse the same TI immediately after a timeout.
7. **Connections on Arduino Ethernet/WiFi.** Server: `listen` on 502 is mandatory; allow a configurable additional port (4.1). Connection count is device-limited (e.g. a few sockets); the guide's overflow policy is "close the oldest unused connection" (4.2.1.1). Cost on AVR: a last-activity timestamp (4 bytes) per slot. Access control (IP list) is optional; if implemented, it should be a compile-time or registered feature. The two-pool "priority" scheme is probably over-scoped for AVR.
8. **Keep-alive and NODELAY.** Whether the Arduino `Client` API exposes these depends on the library; the guide recommends them (4.3.2). Where not available, implement an application-level idle timeout to reap dead connections (the guide describes half-open connections as a real case, 4.2.2).
9. **Client reconnect.** After reboot, use a different local source port (4.2.2.3) - many Arduino stacks pick ephemeral ports automatically; where the port is fixed, vary it.
10. **Gateway TCP -> serial flow (assembled from this guide; guide text is thin).** Facts available: UI is the serial slave address (4.4.1.2); gateway enforces serial one-at-a-time behaviour even if TCP clients pipeline (4.4.1.2); exceptions 0A (gateway paths not available) and 0B (target failed to respond) exist and "the gateway generates" them (4.4.2.5); a gateway discards requests carrying a non-significant UI such as 0xFF (4.4.1.2); response keeps the request's TI and UI (3.1.3, 4.4.2.5). Everything else is a design choice, taken from the serial/application references and not from this guide: queue or serialise pending TCP requests (with TI/connection kept per queued request, bounded by NumberMaxOfTransaction; when the queue is full, exception 06 is available per 4.4.2.2); strip the MBAP header, prefix UI as slave address, append CRC/LRC; wait for the serial response with the serial response timeout; if none, return 0B; if no serial route or the line cannot be used, return 0A; on success re-wrap in MBAP with the original TI and UI. Broadcast (UI 0) behaviour is not defined here (see 10).
11. **Serial -> TCP gateway (client TCP/IP gateway, Fig. 10).** The guide gives only the figure. The gateway must act as a TCP client and map a serial slave address to a remote (IP, unit id); the mapping is entirely a local design matter.
12. **Shared PDU core.** Only the ADU wrapper differs: TCP header handling (TI/PI/Length/UI) versus serial address and CRC/LRC. Keep the TCP-specific state (TI, connection id, UI) in the transaction context, as the guide's server does (4.4.2.2: connection id, TI, UI), so the PDU core stays transport-free.

---

## 10. Ambiguities and conversion problems

1. **MBAP table 3.1.3** is scrambled: row labels (Transaction Identifier / Protocol Identifier / Length / Unit Identifier) are not aligned with their sizes and "initialised by/recopied by" columns; "Length 2 Bytes ... 0 = MODBUS protocol / Number of following bytes" mixes the Protocol Identifier and Length descriptions. Resolved with the bullet list below the table and the example in 4.4.1.2. Sizes TI=2, PI=2, Length=2, UI=1 are consistent with "header is 7 bytes".
2. **Worked example (4.4.1.2)** values are listed out of order in the text; the Length value for the example is shown as "0x0006" and PI "0x0000", ordering inferred.
3. **Exception code table (4.4.2.5)** is column-scrambled: names (Illegal Function Code, Illegal Data Address, Illegal Data Value, Server Failure, Acknowledge, Server Busy, Gateway problem x2) and comments are interleaved across rows. Mapping to codes 01-06, 0A, 0B is by order; the two "Gateway problem" rows are inferred as 0A = "Gateway paths not available", 0B = "targeted device failed to respond". The names are as written in this guide; for authoritative code names (e.g. whether 04 is "Server Device Failure" in the Application Protocol spec) consult the application protocol reference.
4. **Figures** (1, 4, 5/6, 7, 10-17, 19-24) are text-extracted with positions lost. State/transition tables in section 8 are reconstructions; arrows (especially in Fig. 7, 11, 13, 15) are uncertain. The contents of Figs. 22, 23, 24 (class and sequence diagrams) are absent from the text; only prose after them survives.
5. **Unspecified by the guide (not filled from memory):**
   - Maximum ADU / maximum Length value and the valid Length range; what a server does on a Length that does not match the PDU (only "Error on MBAP -> indication discarded" is in Fig. 16, and "error on MBAP" is not defined beyond the Protocol Identifier check in the text).
   - Whether responses must be returned in request order when several are pipelined.
   - Client behaviour on Protocol Identifier != 0 in a response (Fig. 13 has an [Other_protocol] branch with unclear target) and on a Length or Unit Identifier mismatch.
   - Handling of several ADUs in one TCP segment or a partial ADU (guide only advises one ADU per segment and says Length allows detecting boundaries).
   - Default response timeout and retry count (deliberately none, 4.4.1.4); whether a retry reuses the transaction identifier; Transaction Identifier wrap-around.
   - Gateway behaviour: broadcast (UID 0) via gateway; when 0A versus 0B is generated; gateway timeout values; handling of requests to unit ids with no route; gateway connection handling. The guide says only that the gateway ensures compatibility with the serial one-at-a-time rule (4.4.1.2) and generates 0B (table, 4.4.2.5).
   - Idle timeout for connections (the guide leaves it to application timers, 4.3.2 SO-KEEPALIVE text) and no numeric connection limits (4.2.1.1).
   - Who closes: rule 2 (keep open) versus "the client has to initiate a connection closing" at end of communications (4.2.1.2); and servers closing idle connections under pressure ("oldest unused") - consistent only if "ended" is defined by the application.
   - Whether a plain TCP server should reject requests with a non-0xFF/0 Unit Identifier. The guide's reference to a gateway "simply discarding" PDUs with a non-significant UID applies to gateways.
6. **Inconsistent parameter names:** "NumberMaxOfSeverTransaction" (sic) in 4.4.2.1 vs "NumberMaxOfTransaction" in 4.4.2.1/4.4.2.2; Fig. 9 is called "Figure 39" in the 4.3.1 text; "MPAB header" in 4.4.1.2 is a typo for MBAP.
7. **Encoding:** the source text is not valid UTF-8 (legacy bullet characters), no data affected beyond bullets.
8. **Dated content:** the guide cites Application Protocol Specification V1.1a [1] for PDU encoding; nothing in it covers PDU size limits, so consult the sibling reference.
