# 70 - MODBUS/TCP Security (mbaps) summary

These are our notes on the MODBUS/TCP Security specification, published by the Modbus Organization (modbus.org). It belongs to its publisher and is not included in this repository. Short passages are quoted and marked as quotations; everything else is in our own words.

Source: `.work/standards/text/modbussecurityprotocol.txt`, MB-TCP-Security-v36, 2021-07-30 (20 pages, 1374 lines).
Facts below are from the text; section numbers are the spec's own (Section 5 = Introduction ... Section 11 = Appendix A). Section 10.x are the TLS requirement subsections. Items under "MinModbus notes" are my own and labelled as such.

Conversion quality: text is readable. Sidebar boxes (Sections 5, 6.2, 8.4) are interleaved with line numbers ("TL1S07", "ar1e12") but the content is recoverable. Figures 1-4, 6-8, A.1-A.3 are images and lost (only captions and Tables 5/6 survive). The trademark symbol is a U+FFFD. Requirement IDs R-09 and R-15 do not appear anywhere in the text.

Keyword convention (Section 1): MUST/SHALL/REQUIRED mandatory; SHOULD/RECOMMENDED = desired, ignorable only with full understanding; MAY/OPTIONAL truly optional. "Unconditionally compliant" = all MUST met; "conditionally compliant" = all MUST but not all SHOULD. Section 2: normative statements are tagged `R-n`.

## 1. What it is

- Modbus/TCP Security, "mbaps" (Modbus Security Application Protocol), is the mbap (Modbus/TCP) protocol carried inside TLS. IANA name `mbap/TLS/TCP`, system port **802** (Sections 5, Table 4, Appendix A). Plain mbap is port 502.
- Stack: TCP, then TLS Record Protocol, then the unchanged mbap ADU carried as TLS Application Data (Sections 6.1, 6.2, 8.1, Appendix A). TLS Record ContentType = 23 (Application), version {3,3} for TLS 1.2, record length MUST NOT exceed 16384+2048 = 18432 (Appendix A). The ADU is the "content" of the TLS record (Figure A.3).
- **The MBAP header does not change.** R-05: no change to mbap as a consequence of encapsulation. Section 6.2: "mbap ADU which is unchanged in the mbaps profile". Section 7: no modification to the standard function codes; the Modbus Application Protocol spec [MB] and the TCP implementation guide [MBTCP] are the base (Table 2). The unit identifier is therefore as in [MBTCP]; this spec says nothing more about it.
- Analogy given: mbap : mbaps = http : https (Section 6.1).
- TLS PSK is explicitly not considered, because it cannot transfer role information (Section 6.1).
- Roles are carried in the client's X.509v3 certificate; authorization is vendor specific and done by the server per request (Sections 6.2, 8.4).
- Rationale: TLS chosen after analysing industry data flows against IEC 62443-3-3 and 62443-4-2 (Section 5).
- Other design facts: TLS 1.2 is the basis; "newer versions will be considered as their implementations become widely adopted" (Section 6.2).

## 2. Requirements by topic

Strength as written. IDs in brackets.

### TLS version and basics (Sections 6.2 sidebar list, 10.1)
- TLS 1.2 (RFC 5246) or newer MUST be the transport [R-01, R-32]. Devices MUST conform to RFC 5246 [R-33].
- MUST NOT negotiate down to TLS 1.1, 1.0 or SSL 3.0 [R-34]. MUST NOT negotiate SSL 2.0 and SSL 1.0 per RFC 6176 [R-35].

### Mutual authentication and handshake (Sections 6.2, 8.2, 10.2.3)
- Mutual client/server authentication MUST be used [R-02, R-06, R-41].
- Server MUST send CertificateRequest [R-07]. Client MUST send its Certificate when asked [R-08].
- If the client sends no certificate: server MUST send a fatal alert and terminate [R-10]; servers MUST reject such a handshake [R-44]. After a fatal alert the connection MUST NOT be resumed (RFC 5246 7.2.2) [R-11].
- Each peer sends its certificate chain; the receiver verifies each signature up the chain, validates the path to a trusted root, and "check[s] the revocation status of each certificate in the chain" (Section 8.2, Table 5 rows 4 and 9; stated in descriptive text, not an R-number).
- Devices MUST send the entire chain down to the root CA [R-46].
- The server's own certificate may also contain a role; "this role is not used by the client" (Table 5 row 3).

### Certificates (Sections 6.1, 8.4, 10.2.3)
- X.509v3 per RFC 5280 MUST be the credentials [R-03, R-47]. Cipher must accommodate X.509v3 certificates [R-13].
- Certificates SHOULD be CA signed [R-45]. Text says self-signed device certificates may be used against trust anchors, but CA signed is recommended (Section 10.2.3, descriptive).
- Client MUST be provisioned with its domain certificate [R-19].
- Role extension: see Section 4 below.
- Example certificate (Figure 5): RSA 2048, sha256WithRSAEncryption, Key Usage critical (Digital Signature, Non Repudiation, Key Encipherment), SAN with IP addresses, role OID extension. It is an example, not a requirement.

### Cipher suites (Section 8.3, 10.2)
- Suites MUST be in the IANA TLS registry [R-12, R-38]. Descriptive: only suites not known to be weak "should" be used (Section 8.3).
- Mandatory minimum with an RSA private key: `TLS_ECDHE_RSA_WITH_AES_128_GCM_SHA256` [R-14] (MUST).
- RSA key exchange MUST be provided "as specified by the mandatory cipher suite" [R-39].
- ECC key exchange SHOULD be provided [R-40]. If ECC is used: MUST support at least P-256 [R-61]; MUST support at least `TLS_ECDHE_ECDSA_WITH_AES_128_GCM_SHA256` [R-62]; MUST list curves in ClientHello via Supported Elliptic Curves extension (RFC 4492) [R-63]; MUST list point format via Supported Point Format extension [R-64].
- SHOULD provide a counter-mode (GCM) suite [R-36]; examples given: `TLS_RSA_WITH_AES_128_GCM_SHA256` {0x00,0x9C}, `TLS_ECDHE_ECDSA_WITH_AES_128_GCM_SHA256` {0xC0,0x2B}.
- MUST NOT negotiate `TLS_NULL_WITH_NULL_NULL` [R-37].
- Encryption: if the scenario requires encryption, an encrypting suite MUST be chosen [R-48]; if encryption is not required, a suite with NULL bulk encryption MUST be chosen [R-49].
- Clients that support both bulk-encrypting and NULL suites SHOULD put NULL suites last in preference [R-66]. Servers SHOULD be able to enable the authentication-only suite `TLS_RSA_WITH_NULL_SHA256` [R-67].

### MAC and PRF (Sections 10.2.5, 10.2.6)
- MUST NOT use HMAC-MD5 [R-50], HMAC-SHA-1 [R-51], or a NULL MAC [R-53]. MUST provide HMAC-SHA-256 [R-52].
- PRF: MUST NOT provide HMAC-SHA-1 for the PRF key-block derivation [R-54]; MUST provide HMAC-SHA-256 [R-55].

### Session resumption (Sections 8.2, 10.2.3)
- Resumed-session handshake SHOULD be supported on client and server [R-42]. Session tickets MAY be supported [R-43].
- Descriptive: session-ID resumption is preferred (server caches state; more widely supported; less client burden). Tickets put state on the client (less server memory, more network use, slower).
- Resumption reduces negotiation to 1 application round trip and avoids the public/private key operation (Section 8.2). The server must cache the role with the session ID, and the role MUST be associated with the resumed session (Sections 8.2, 8.4: "must be associated", lowercase).

### Fragment length, compression, renegotiation (Sections 10.3-10.5)
- MUST provide the Maximum Fragment Length Negotiation extension (RFC 6066) [R-57] and MUST be able to negotiate a max fragment length of 2^9 = 512 bytes [R-58]. (Written "29 (512)" in the conversion; superscript lost.)
- ClientHello CompressionMethod MUST be NULL [R-59].
- MUST provide the Renegotiation Indication Extension (RFC 5746) [R-60].

### Other
- Cryptography import/export compliance MUST be determined early in development [R-56].
- Certificate management depends on a PKI; details "not materially important" to implementation (Section 9).
- Client/server specific: R-07, R-08 (roles in handshake), R-10, R-44, R-30 are server-side; R-19, R-20, R-63, R-64 (ClientHello), R-59 are client-side. No connection-handling rules (timeouts, max connections, keep-alive) are in this spec.

## 3. Requirement table (R-IDs)

All IDs present in the text. Level: M = MUST/MUST NOT, S = SHOULD, O = MAY.

| ID | Level | Topic | Sect. |
|---|---|---|---|
| R-01 | M | TLS 1.2+ as transport | 6.2 list |
| R-02 | M | Mutual authentication | 6.2 list |
| R-03 | M | X.509v3 (RFC 5280) credentials | 6.2 list |
| R-04 | M | If AuthZ enforced, use role from certificate extension | 6.2 list |
| R-05 | M | No change to mbap | 6.2 list |
| R-06 | M | Mutual auth in handshake | 8.2 |
| R-07 | M | Server sends CertificateRequest | 8.2 |
| R-08 | M | Client sends Certificate when requested | 8.2 |
| R-10 | M | No client cert: fatal alert, close | 8.2 |
| R-11 | M | No resume after fatal alert | 8.2 |
| R-12 | M | Cipher suite in IANA registry | 8.3 |
| R-13 | M | Cipher accommodates X.509v3 | 8.3 |
| R-14 | M | Minimum TLS_ECDHE_RSA_WITH_AES_128_GCM_SHA256 (RSA key) | 8.3 |
| R-16 | S | Server provides role-based AuthZ | 8.4 |
| R-17 | M | If AuthZ provided, comply with 8.4 | 8.4 |
| R-18 | M | AuthZ needs: cert Role ext, server AuthZ algorithm, rules DB | 8.4 |
| R-19 | M | Client provisioned with domain cert | 8.4 |
| R-20 | S | Client cert includes Role extension | 8.4 |
| R-21 | M | Role OID 1.3.6.1.4.1.50316.802.1 | 8.4 |
| R-22 | M | Role is ASN.1 UTF8String | 8.4 |
| R-23 | M | No role in cert: provide NULL role to AuthZ | 8.4 |
| R-24 | M | AuthZ algorithm defined by vendor | 8.4 |
| R-25 | M | Rules DB syntax/semantics defined by vendor | 8.4 |
| R-26 | M | Rules DB provisioned by end user per vendor design | 8.4 |
| R-27 | M | Rules DB configurable by end user | 8.4 |
| R-28 | M | No unchangeable hardcoded default roles | 8.4 |
| R-29 | M | Cert role values consistent with vendor DB design | 8.4 |
| R-30 | M | Server extracts role from client cert | 8.4 |
| R-31 | M | Rejected request returns exception 01 | 8.4 |
| R-32 | M | TLS 1.2 or better | 10.1 |
| R-33 | M | Conform to RFC 5246 | 10.1 |
| R-34 | M | No downgrade to TLS 1.1/1.0/SSL3 | 10.1 |
| R-35 | M | No SSL 2.0/1.0 | 10.1 |
| R-36 | S | Provide a counter-mode (GCM) suite | 10.2.1 |
| R-37 | M | No TLS_NULL_WITH_NULL_NULL | 10.2.1 |
| R-38 | M | Suites in IANA registry | 10.2.1 |
| R-39 | M | RSA key exchange | 10.2.2 |
| R-40 | S | ECC key exchange | 10.2.2 |
| R-41 | M | Mutual auth handshake supported | 10.2.3 |
| R-42 | S | Resumed-session handshake | 10.2.3 |
| R-43 | O | Session ticket resumption | 10.2.3 |
| R-44 | M | Server rejects handshake with no client cert | 10.2.3 |
| R-45 | S | CA-signed certificates | 10.2.3 |
| R-46 | M | Send whole chain to root | 10.2.3 |
| R-47 | M | Certs conform to RFC 5280 | 10.2.3 |
| R-48 | M | Encryption-required: encrypting suite | 10.2.4 |
| R-49 | M | Encryption-not-required: NULL bulk suite | 10.2.4 |
| R-50 | M | No HMAC-MD5 | 10.2.5 |
| R-51 | M | No HMAC-SHA-1 | 10.2.5 |
| R-52 | M | Provide HMAC-SHA-256 | 10.2.5 |
| R-53 | M | No NULL HMAC | 10.2.5 |
| R-54 | M | No HMAC-SHA-1 in PRF | 10.2.6 |
| R-55 | M | Provide HMAC-SHA-256 in PRF | 10.2.6 |
| R-56 | M | Export/import compliance | 10.2.7 |
| R-57 | M | Max Fragment Length extension | 10.3 |
| R-58 | M | Negotiate 512-byte fragments | 10.3 |
| R-59 | M | CompressionMethod NULL | 10.4 |
| R-60 | M | Renegotiation Indication extension | 10.5 |
| R-61 | M | ECC: P-256 | 10.2.2 |
| R-62 | M | ECC: TLS_ECDHE_ECDSA_WITH_AES_128_GCM_SHA256 | 10.2.2 |
| R-63 | M | ECC: Supported Elliptic Curves in ClientHello | 10.2.2 |
| R-64 | M | ECC: Supported Point Format in ClientHello | 10.2.2 |
| R-65 | M | One role per certificate; whole string is the role | 8.4 |
| R-66 | S | Client: NULL suites last | 8.3 |
| R-67 | S | Server: able to enable TLS_RSA_WITH_NULL_SHA256 | 8.3 |

Conformance levels in the Modbus sense (classes) do not exist here; only the generic MUST/SHOULD compliance definition in Section 1. No standardised profile for constrained devices is defined.

## 4. Authorization model (Section 8.4, 6.2)

- Two steps (Section 8.4): (1) during the full handshake, when the server receives the client Certificate (message 8, Figure 6), the server extracts the role from the certificate and caches it; on resumption the role must be tied to the resumed session. (2) On every request, the server's AuthZ algorithm takes the role and the Modbus request and returns AUTHORIZED or NOT_AUTHORIZED "to perform the indicated function on the indicated resource" using the provisioned Roles-to-Rights Rules Database. Authorization runs on every request (Section 6.2).
- Role encoding: X.509v3 extension with OID `1.3.6.1.4.1.50316.802.1` (Modbus.org private MIB, PEN 50316) [R-21], value ASN.1 UTF8String [R-22], exactly one role, whole string is the role [R-65]. Example: "Operator" (Figures 5, 9). Absent role: server passes a NULL role to AuthZ [R-23].
- Mapping of role to function codes/addresses: **not defined.** Algorithm and database syntax/semantics are vendor defined [R-24, R-25], end-user configurable [R-26, R-27], with no unchangeable hardcoded default roles [R-28]. Role strings in certs must match the vendor's design [R-29].
- Unauthorised request: exception code **01 (Illegal Function)** [R-31]; stated also in Sections 6.2 and 8.4.
- The AuthZ function and database may be on the device or remote; the protocol for remote is out of scope (Section 8.4).
- Authorization support itself is only SHOULD on servers [R-16]; if provided, all of 8.4 MUST be met [R-17].
- Client-side authorization is not specified; the server's role in its certificate is "not used by the client" (Table 5).

## 5. MinModbus notes (mine, not from the spec)

The spec gives **no resource figures** (RAM/flash/handshake time). Everything below on sizes is general knowledge, not from the text.

Library boundary
- Recommended: do not implement TLS in MinModbus. mbaps = unchanged MBAP over a TLS byte stream, so MinModbus can treat a TLS-capable Arduino `Client` as just another `Client`. Port 802 is only a choice by the sketch when constructing the `Server`. This keeps the footprint rule intact and costs nothing when unused.
- What the library would add, all optional: (a) a role-check hook called per request, (b) a way for the sketch to tell the library the role of the connection, (c) a documented note that server-side framing (MBAP over a TLS `Client`) needs nothing else. Note R-10/R-44 (rejecting no-cert clients) is TLS-library configuration, not Modbus.

AVR (Uno/Mega)
- Estimate from general knowledge: a TLS 1.2 stack with ECDHE, X.509 chain validation and AES-GCM needs tens of KB of flash and, due to the 16 KB TLS record buffer by default (R-57/58 allow a 512-byte fragment, which helps), several KB of RAM at minimum plus certificate storage; this exceeds the 2-8 KB RAM of Uno/Mega in practice. Existing small AVR TLS libraries (e.g. BearSSL ports) target boards with much more RAM or use reduced profiles. Treat mbaps as not feasible on Uno/Mega; plausible only with an external TLS-terminating gateway (a gateway device does TLS, plain mbap/RTU toward the AVR). That fits the library's planned gateway role.
- R-14 etc. (RSA/ECDHE, SHA-256, GCM, chain validation with revocation checking) are heavy even for 32-bit MCUs without hardware crypto.

ESP32
- Feasible: mbedTLS is in the ESP-IDF; Arduino-ESP32 `WiFiClientSecure` (client) and the `NetworkClientSecure`/secure server variants provide TLS with client certificates (`setCACert`, `setCertificate`, `setPrivateKey`). Supports TLS 1.2, ECDHE, AES-128-GCM, SHA-256, max fragment length and secure renegotiation config options (to be verified against the actual SDK version; mine, not tested). Reading the peer certificate's custom extension (the role OID) needs access to the mbedTLS peer certificate structure (`mbedtls_x509_crt` extensions); the Arduino wrapper may not expose it, so a small helper or direct mbedTLS call could be required. Not verified.
- The Arduino secure-server support for requiring client certificates is uneven; may need ESP-IDF `esp_tls` or `mbedtls` directly.

Server-side authorization hook in a no-heap design
- A hook as a plain function pointer (or compile-time optional callback) with signature along the lines of `bool authorize(const char* role, uint8_t fc, uint16_t addr, uint16_t qty)` invoked before the register-table dispatch, returning false to produce exception 01 (R-31). Role passed as a short fixed buffer (`MODBUS_ROLE_MAX` flag) stored per connection slot, filled by the sketch/glue after the handshake (the library cannot read certificates itself). No role present: pass empty string (R-23 NULL role).
- Cost: one pointer plus one role buffer per connection slot (RAM only when enabled via build flag); about a call and branch in the dispatcher. Resumed-session role binding (Section 8.2/8.4) is a concern of the glue that owns the TLS session cache, not the library.
- The rules database (R-25 to R-28) stays in the sketch; the register table in flash could optionally carry per-range permission bits as one way to implement it, but the spec does not require this.

Gateway
- A TLS-terminating gateway would translate mbaps to RTU/ASCII/plain TCP; it should apply the AuthZ check itself before forwarding because downstream links carry no role.

## 6. Ambiguities and oddities in the text

1. **Mandatory suite vs key type.** R-14 mandates `ECDHE_RSA_WITH_AES_128_GCM_SHA256` only "when using an RSA private key"; R-39 requires RSA key exchange "as specified by the mandatory cipher suite" (but ECDHE_RSA is ECDHE key exchange with RSA signature, not RSA key exchange); R-62 mandates ECDHE_ECDSA only if ECC is used; R-40 makes ECC only SHOULD. What an ECC-only (no RSA) device must support is not stated.
2. **NULL suites vs other rules.** R-49 says non-encrypted scenarios MUST use NULL bulk encryption; R-37 and R-53 prohibit NULL cipher and NULL HMAC; R-67 recommends `TLS_RSA_WITH_NULL_SHA256` (NULL cipher with SHA-256 MAC, which is consistent), but also R-50-R-51 forbid SHA-1 MAC. How a device decides "encryption not required" is not specified. Note too that TLS 1.2 NULL-cipher suites provide integrity/authentication only.
3. **Revocation.** Revocation checking is required in Table 5 text but no CRL/OCSP mechanism or R-number is given (CDP/CRL appear in the glossary only).
4. **Role OID wording.** R-21 calls it "Modbus.org PEM OID"; it is a plain ASN.1 OID (PEM is an encoding). Figure 5 shows "RoleOID:1.3.6.1.4.1.50316.802.1" with value "Operator"; whether the extension is marked critical is not stated.
5. **Role in server certificate** may exist but is unused by the client (Table 5); the client-side role semantics are undefined.
6. **"must" in lowercase** in Sections 6.1, 8.2, 8.4 (e.g. role "must be associated with the resumed session") are not tagged R-n and so are not formally normative.
7. **Missing IDs** R-09 and R-15; numbering out of order (R-61..R-67 added later); R-65 appears inside Section 8.4.
8. **TLS 1.3** not addressed; R-01/R-32 say "or newer / or better", yet the cipher and key-exchange rules (RFC 5246 style) would not map directly onto TLS 1.3. Section 6.2 says newer versions "will be considered".
9. **Max fragment length** (R-57/58): MUST be able to negotiate 512 bytes, but record limits in Appendix A mention 18432; no statement on whether a server MUST refuse larger fragments or how many MBAP ADUs may be in one record. Modbus ADUs (max 260 bytes for TCP) fit in a 512-byte fragment including MAC/padding is not stated.
10. **Section 10.4 reference.** Appendix A refers to "section 10.4 TLS Compression" for CompressionMethod; matches. The Table of Contents numbering and body line numbers are conversion artefacts and are not meaningful.
11. **Unit identifier / port reuse.** Not discussed; whether a gateway behind mbaps should treat Unit ID as in [MBTCP] is not covered.
12. **Connection handling** (idle timeout, max simultaneous clients, behaviour on failed handshake beyond R-10) is not specified.
