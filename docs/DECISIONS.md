# Design decisions

Decisions that shape the library, with their reasons, so that they are not reopened by accident.
Newest last. Decisions are added when the owner makes them; open questions are not listed here.

The first three are carried over from MinShell, the sibling library, because they define the
family. They are recorded as the starting position of this project.

## Footprint comes first

Small flash and RAM use on AVR is the defining property and wins against convenience, generality
and elegance. Every change is measured, and sizes are compared in CI once the footprint sketches
exist.

## No heap

The library allocates nothing at run time. All state is in fixed-size members whose sizes are set
by build flags. RAM use is known when the sketch is built and does not change while it runs.

## No code pull requests from outside

Reports and requests come as issues; every change is written by the maintainer and measured
before it is merged. The reasons are in [CONTRIBUTING.md](../CONTRIBUTING.md).

## The 2016 code is the starting point, kept as history

The old slave is kept as the first commits of the repository and in `legacy/` until the new code
replaces it. The history was rewritten once, before the first release, to hold only that code
and a short README.

## Neither the standards nor the notes on them are in git

Protocol facts in design and code come from the Modbus specifications, which the Modbus
Organization publishes, and the code and the tests name the document and the section. The
specification documents are not added to the repository. Nor are the maintainer's working notes
on them: they were in `docs/reference/` at first and were taken out, with their history, before
the repository was made public (2026-12-27).

## The first version is a server only

The first version answers requests; it does not send them. A client needs timeouts, retries and a
request queue, which makes it a different library in practice, and the register map in flash,
which is what this library adds, is a server feature. A client and a gateway are not ruled out
for later. Until one is planned, the server is not shaped for them where that would cost flash or
RAM on an AVR server build.

## Own protocol core

The library is not built on nanoMODBUS or another stack. nanoMODBUS, the only credible base, has
no ASCII, and its transport is a blocking read with a timeout, which fits badly with a `loop()`
that polls several endpoints. What it would save (the checksums and the parsing of a few function
codes) is the small part, and a wrapper adds a layer, against the size priority. This is a
judgement and not a measurement; nanoMODBUS is to be included in the footprint comparison.

## No code shared with MinShell

Neither library includes or needs the other, so neither costs the other anything. An example in
which shell commands and Modbus registers reach the same variables is possible later.

## Platforms: AVR and ESP32

Uno and Mega class AVR boards, and ESP32, the same as MinShell. AVR is where the footprint is
measured.

## Transport order: ASCII, then RTU, then TCP

ASCII is built first. Its frame starts with `:` and ends with CR LF, so finding the frame needs no
measurement of silence on the line, and it can be tested on a desktop. RTU follows: its frame ends
on 3.5 character times of silence, which a polled `Stream` sees only as well as the loop allows,
so it needs a board early. TCP will be done and is not urgent. Each transport is a separate
endpoint type that costs nothing when it is not used.

## Secure TCP is out of scope

The library does not implement TLS. A TCP endpoint takes any `Client`, so a sketch can pass one
that is already a TLS client. The authorization by role that MODBUS/TCP Security describes is not
built.

## Terms: server and client

The API and the documents say server and client, as the current Modbus documents do. Checked in
their text: the Application Protocol V1.1b3 (2012), the TCP implementation guide V1.0b (2006) and
MODBUS/TCP Security (2021) use client and server. The serial line specification V1.02 (2006),
still the current edition, calls the bus nodes master and slave, and states the relation: "On
MODBUS serial line the client role is provided by the Master of the serial bus and the Slaves
nodes act as servers." Master and slave are used only where that specification's own terms are
meant, and once in the README as the names people search for.

## Broadcast: function codes 05, 06, 15 and 16

A request to serial address 0 is carried out and never answered. It is accepted for function
codes 05, 06, 15 and 16 only; any other broadcast is dropped without an answer. The serial line
specification says only that broadcasts "are necessarily writing commands"; PI-MBUS-300 allows
broadcast for exactly these four and says "not supported" for the others, including 22 and 23.
Checked in the text of both.

## Tested against a client that is not our own code

Besides its own tests, the library is driven by an independent Modbus client written in Python,
on the desktop build and on boards. Tests that use only our own framing prove the library against
its own idea of the protocol. The Python library is chosen when the tests are set up.

## Open source, once the repository is ready to show

The library will be open source. The repository stays private until it has been checked for
sensitive data and enough is decided and written down for it to stand up to a reader. MinShell
has been released, so its release no longer holds this one back.

## Function codes of the first version

The first version builds the eight data-access functions: 01, 02, 03, 04, 05, 06, 15 and 16. A
sketch that does not use one of them does not pay for it. 43/14, Read Device Identification, is
an optional part: its objects are strings, which fit a table in flash, and the three mandatory
ones are VendorName, ProductCode and MajorMinorRevision. 22 and 23 are not built in the first
version; they can be added later from the same read and write steps. A request with a function
code that is not built is answered with exception 01.

## Serial diagnostics: a later, optional module

Function codes 07, 08, 11, 12 and 17 are not in the first version. The serial line specification
says the diagnostic counters "should be managed by any slave", so leaving them out is a
deviation from a recommendation and not from a requirement. They need RAM in every serial
endpoint: eight 16-bit counters, and for 11 and 12 an event counter and an event log of up to 64
bytes. When they are built they are a separate module that costs nothing unless it is included,
and its RAM use is measured then. The core is not shaped for it where that would cost flash or
RAM.

## RTU: the frame ends on t3.5; t1.5 is not checked

An RTU frame ends when the line has been silent for 3.5 character times, measured between polls
with an adjustable timeout. The gap between two characters inside a frame is not checked. The
serial line specification says that after more than 1.5 character times of silence the frame
"is declared incomplete and should be discarded by the receiver". A polled `Stream` cannot see
that gap: the receive buffer of the core hides when each byte arrived, so the library knows only
when it read the byte. A check made on poll times would cost flash and RAM and would discard good
frames when `loop()` is slow or an adapter delivers bytes in bursts. A frame damaged in this way
is rejected by its CRC. This is a deviation from the specification and is documented as one.

## ASCII: no timeout between characters

The serial line specification says of ASCII frames: "Unless the user has configured a longer
timeout, an interval greater than 1 second means an error has occurred." The library does not
measure that interval. A `:` always starts a new frame, so a frame that was never finished is
dropped when the next one begins, and nothing is answered to it either way. Leaving the timer out
saves a timestamp in every ASCII endpoint and the code that compares it. This is a deviation from
the specification and is documented as one.

## Frame buffer: 256 bytes by default, smaller by build flag

Each endpoint has one frame buffer, and its default size is 256 bytes on every platform, the
largest serial frame the standard allows. With the default, every request that the standard
allows fits. The size is a `MODBUS_*` build flag, as the buffer sizes are in MinShell, so a
sketch that is short of RAM sets it lower; a request that does not fit the buffer is then
refused. For small boards the recommended size is one that holds a request writing 32 registers,
which is what the 2016 code had (73 bytes). The recommendation is written next to the flag in
the source and in the documents. The size of a TCP frame, 260 bytes, is settled with TCP.

## The first release has all three transports

The first release waits until ASCII, RTU and TCP all work. The order in which they are built
does not change.

## The register map keeps the four Modbus tables apart

Coils, discrete inputs, input registers and holding registers are four separate address spaces
in the map, as in the data model of the Application Protocol. Coil 10 and holding register 10
are different items, and the function code of a request selects the table. This is what client
software expects. The standard also allows a device to lay the tables over each other in one
address space; the library does not do that by itself.

Each of the four tables has its own definition in the sketch: four lists, and not one list in
which every entry names its table. A sketch defines only the tables it has. The 2016 code had
one address space, in which 03 and 04 read the same registers, so this is a new design and not
one carried over. What an entry looks like, and what the four definitions cost in flash, is
part of the table design and is measured there.

## A write is checked as a whole before anything is written

A request that writes several items (15, 16) is first walked through without writing: every
address must exist in its table and be writable. If one is not, the request is answered with an
exception and nothing has been changed. Only then are the values written.

The check does not call the functions behind function entries, because calling a write function
is the write. So a function entry cannot refuse a value during the check. If it refuses during
the write, the items before it are already written, and the request is answered with an
exception. This is the one case in which a refused request leaves a change behind, and it is
documented.

## TCP: every unit identifier is answered

A TCP endpoint does not look at the unit identifier of a request and copies it into the answer.
The TCP implementation guide says that for a server addressed by its IP address "the MODBUS Unit
Identifier is useless. The value 0xFF has to be used", and that 0 "is also accepted". A TCP
endpoint therefore has no address of its own, and there is no code that compares one. Checked in
the text of the guide (V1.0b).

## The test client is pymodbus, at a fixed version

The independent Python client is pymodbus. Of the libraries looked at it is the only maintained
one with ASCII, RTU and TCP clients, and it can run ASCII and RTU framing over a TCP socket,
which lets the desktop build be tested without a serial port. Its interface changes between
minor releases, so the tests name one exact version. It has no way to send a damaged frame, so
the tests that need one (a wrong checksum, a frame cut short, the silence after a broadcast)
write the bytes themselves and compare the bytes that come back. This was taken from the
documentation and source of pymodbus 3.17.0.

Done on 2026-12-27 with pymodbus 3.17.0, which needs Python 3.11 or later:

- The version is fixed in `test/pymodbus/requirements.txt`. The tests are written for the
  standard library's `unittest`, so pymodbus is the only package they need.
- The server is a desktop program in `test/server/`, the `server` environment of
  `platformio.ini`: the library and the desktop stand-in, with the endpoint on a TCP connection
  (Winsock on Windows, POSIX sockets elsewhere). It listens on 127.0.0.1 only.
- CI runs the tests on Linux. They say nothing about a serial port or a board.
- With the RTU endpoint the same tests run in both framings, and against a board over its
  serial port (`test/device/`, `MINMODBUS_PORT`), which adds pyserial at a fixed version. On a
  board the EEPROM test is left out, so that a developer's board keeps its EEPROM.

## Changes reach `main` as MinShell's do

The process is the same as in MinShell: one topic per branch, named `type/slug` (`feat/`, `fix/`,
`chore/`, `docs/`, `test/`); a pull request to `main` that CI has checked; a squash merge, so
that `main` has one commit for each topic. From the day the repository is public, every change
goes this way, the maintainer's own included. Versions, the changelog and releases follow
[VERSIONS.md](VERSIONS.md) and [RELEASING.md](RELEASING.md), which are MinShell's adapted. Where
the two repositories still differ in process, the difference is removed and not kept.

## A table entry names a handler

Each table is a list of entries in flash. An entry is 8 bytes: the start address, the number of
items (one byte, so at most 255; a larger block takes two entries), a flags byte, a handler
function and an argument for it. The library offers handlers for constants in flash, words and
bytes in RAM, bits packed in RAM, and words and bytes in EEPROM. A sketch names the ones it uses,
and only those are linked. A function entry is a handler written in the sketch: it receives its
argument, the index of the item inside the entry, the value and whether this is a write, and
returns 0 or an exception code. The same way a sketch can add storage the library does not know.
The map takes no RAM.

The other layout that was measured gives each entry a kind code and one routine that switches on
the kind. Its entry is 6 bytes, but every kind is then linked whether it is used or not: a
holding table with one RAM entry was 418 bytes larger on an Uno, and the same size only after
six build flags.

## An address is looked up by itself

One small routine finds the entry for a single address and serves the write check, reading and
writing. A request may therefore run across entries, and nothing in the map has to be sorted.
The write check of an earlier decision is the same loop run once more before the write, in a
mode that reads only the flags byte and calls no handler; it cost 44 bytes on an Uno for a
device with a holding table.

This is the small way and not the fast one: the table is searched for every item, and twice for
a write. A walker that finds the entry once for a run of addresses was measured too. It is
faster and about 100 bytes larger, and it is kept as a build option for applications where the
time matters. It costs nothing when it is not chosen.

## Request code in four parts

Reading bits, writing bits, reading words and writing words are four functions. The tables a
sketch defines name the ones they need, so a device without coils does not carry the bit
functions and a read-only device does not carry the write functions. One shared function for
all of them was measured: it makes a device with all four tables about 300 bytes smaller and
every smaller device about 350 bytes larger, and it was not taken, because a sketch should not
pay for function codes it does not use.

## 32-bit values: the entry chooses the word order

A 32-bit variable or a float is two registers. A handler for RAM words in swapped order serves it
high word first; the plain RAM handler gives the order of the processor, which on AVR is low
word first. The sketch chooses for each entry by naming the handler, and the one it does not
name costs nothing. The library does not stop a client from writing only one of the two halves.

## What the table design rests on

The decisions above come from measuring code that was written for the purpose, on an Uno with
the pinned compiler: three layouts and two leaner forms, each with the same device. The code was
built and its sizes read; it was not run on a board. The sizes will differ in the library, which
has endpoints, several transports and more checks, so the numbers here say which design is
smaller and not what the library will weigh. How EEPROM writes are committed on ESP32 was left
for the ESP32 build; it is decided below ("EEPROM on ESP32: the sketch commits").

## The map in a sketch: names, read-only entries, EEPROM

Decided with the first library code (2026-12-27):

- The names are written out: `ModbusEntry`, `ModbusHandler`, and the entry macros
  `MODBUS_ROM_WORDS`, `MODBUS_RAM_WORDS`, `MODBUS_RAM_WORDS_SWAPPED`, `MODBUS_RAM_BYTES`,
  `MODBUS_RAM_BITS`, `MODBUS_EEPROM_WORDS`, `MODBUS_EEPROM_BYTES` and `MODBUS_FUNCTION`. The
  measuring code had `Mb` and `MB_`, which is shorter and says less in a sketch.
- An entry is made read-only by wrapping it, `MODBUS_READONLY(MODBUS_RAM_WORDS(...))`, and not
  by a second set of macros. It costs nothing: the entry is still a constant in flash.
- A handler is `uint8_t handler(const void *argument, uint8_t index, uint16_t *value, bool
  write)` and returns 0 or an exception code, as in the measuring code.
- On AVR the EEPROM handlers call avr-libc (`eeprom_read_*`, `eeprom_update_*`), which is what
  was measured; a write changes only the bytes that differ. For ESP32 see "EEPROM on ESP32: the
  sketch commits" below.

A write to a read-only item is answered with exception 02 (illegal data address); the
specification names no code for it. A value above 255 written to a byte entry is refused with
exception 03 (illegal data value) and not cut to its low byte. The handler refuses it while
writing, as a function entry does, so the items of the request before it are written by then.

## EEPROM on ESP32: the sketch commits

Decided with the ESP32 build (2026-12-27). On ESP32 the EEPROM is a copy in RAM of a block in
flash: `EEPROM.write()` changes the copy, and `EEPROM.commit()` writes the whole block, and only
if a byte has changed (read in the EEPROM library of Arduino-ESP32 3.3.12). The EEPROM entries
exist there too, and the library leaves both ends to the sketch: `EEPROM.begin(size)` in
`setup()`, and `if (modbus.poll()) EEPROM.commit();` in `loop()`. A word is stored low byte
first, as on AVR.

It costs nothing on AVR and adds nothing to the request code. What it gives up: the client has
its answer before the flash is written and does not learn of a commit that fails, and a sketch
without the commit line loses what was written at the next reset. The other ways were weighed:

- the handler commits after each item: a write of 16 registers writes the block up to 16 times;
- the request code commits after a write request: it would then know about EEPROM in every
  ESP32 sketch, or need a hook;
- no EEPROM entries on ESP32: a sketch would write its own function entry for the same thing.

## The four tables in a sketch: one `ModbusMap`

Decided with the request code (2026-12-27):

- A sketch names its tables in one `ModbusMap` in flash, always in the order coils, discrete
  inputs, input registers, holding registers, with `MODBUS_COILS(entries)`,
  `MODBUS_DISCRETE_INPUTS`, `MODBUS_INPUT_REGISTERS`, `MODBUS_HOLDING_REGISTERS`, and
  `MODBUS_NO_TABLE` for one the device does not have. Endpoints are given the map, so several
  can serve the same one. It is 28 bytes of flash on AVR and no RAM.
- A table that is only read is written `MODBUS_COILS_READONLY` or
  `MODBUS_HOLDING_REGISTERS_READONLY`. The write code is then not linked, and the writing
  function codes are answered with exception 01, as for a table that is missing.
- When a handler refuses while writing, its own code goes into the exception response: 03 from
  a byte entry given a value above 255, whatever a function entry returns. The library does not
  turn it into 04.

Confirmed by the owner:

- The build flag for the frame buffer is `MODBUS_FRAME_SIZE` (default 256, at least 16), counted
  as an RTU frame, so the largest PDU is three bytes less. A read whose answer would not fit a
  smaller buffer gets exception 03.
- A request whose length does not fit its function code (too short, too long, a byte count that
  disagrees with the quantity or with the length) gets exception 03. The specification gives 03
  for a wrong byte count and says nothing about the other cases.

## The ASCII endpoint

Decided with the endpoint (2026-12-27):

- The class is `ModbusAscii`, and the others will be `ModbusRtu` and `ModbusTcp`:
  `ModbusAscii modbus(Serial, deviceMap, 1, frame);` and `modbus.poll()` in `loop()`. It has no
  virtual functions and takes 10 bytes of RAM on AVR beside its frame buffer (see "The sketch
  gives an endpoint its frame buffer").
- `poll()` writes the whole answer before it returns. With a serial port it therefore takes as
  long as the port needs to accept the answer: on AVR about half a second for the longest frame
  at 9600 baud. Sending a few characters for each call was the alternative; it costs state and
  code and was not taken.
- A frame that does not fit a lowered buffer is dropped without an answer, like a damaged one.
  Answering it with an exception would need the LRC checked without the frame being stored.
- Lower-case hex digits are accepted, and answers are in upper case. The specification names
  only `0`-`9` and `A`-`F` and does not say what a receiver does with lower case.
- The unit address is given to the constructor and can be changed with `setAddress()`, so a
  sketch can keep it in EEPROM. The value is not checked against the range 1 to 247.
- The endpoint does not call `flush()` after an answer, unless it is given a function for
  RS-485 (see below).

## The sketch gives an endpoint its frame buffer

Decided 2026-12-27, before the RTU endpoint was written. An endpoint does not hold its frame
buffer; the sketch defines an array of `MODBUS_FRAME_SIZE` bytes and passes it to the
constructor:

    uint8_t frame[MODBUS_FRAME_SIZE];
    ModbusAscii ascii(Serial, deviceMap, 1, frame);

The reason is the device that offers RTU and ASCII on one port and keeps the choice in EEPROM,
as the 2016 code did with one class and a protocol argument. With a buffer inside each endpoint
such a sketch would carry two, about 530 bytes of RAM on an Uno, one of them never used. With
the buffer passed in, both endpoints are given the same array and the sketch polls the one that
is chosen. A sketch with one mode does not link the other framing.

- Cost, measured with the footprint sketches on an Uno: 36 bytes of flash and 3 bytes of RAM
  for an endpoint (the pointer, and a buffer of 256 bytes where ASCII alone used 255).
- Endpoints that share a buffer must not be polled in turn: a frame is collected over several
  calls of `poll()`. Endpoints on two ports that are both served need a buffer each.
- One class with a mode switch, the shape of the 2016 code, was the alternative. It links both
  framings into every sketch and was not taken.

## The RTU endpoint

Decided with the endpoint (2026-12-27):

- The class is `ModbusRtu`, shaped like `ModbusAscii`:
  `ModbusRtu modbus(Serial, deviceMap, 1, frame, MODBUS_RTU_SILENCE(9600));` and
  `modbus.poll()` in `loop()`. It takes 17 bytes of RAM on AVR beside the frame buffer.
- The silence that ends a frame is an argument in microseconds, and `MODBUS_RTU_SILENCE(baud)`
  works it out: 3.5 characters of 11 bits, and the fixed 1750 microseconds above 19200 baud.
  A `Stream` does not know its baud rate. With a constant baud rate the compiler does the
  division; passing the baud rate itself would link a 32-bit division into every sketch.
  `setSilence()` changes it, for a device that keeps its baud rate in EEPROM.
- A frame is complete at the first `poll()` that finds nothing to read and the silence over,
  counted from the `poll()` that read the last byte. `loop()` therefore has to come round more
  often than the silence lasts while a frame arrives. A longer silence than the specification's
  may be given where bytes arrive in bursts.
- The CRC is computed bit by bit, without the specification's two tables of 256 bytes: flash
  comes before speed. A frame is checked by running the CRC over all of it, its own CRC
  included, which gives 0 for a good frame.
- The time of the last byte is kept as 32-bit `micros()`. A 16-bit time would save 4 bytes of
  RAM and could miss the end of a frame when `loop()` is slow.
- No wait of 3.5 characters at start-up and none before the answer: the answer follows the
  silence that ended the request.
- RS-485 is decided apart, below.

## RS-485: the sketch switches the direction, in a function given to `poll()`

Decided 2026-12-27. On an RS-485 line the transceiver is switched to sending before an answer
and back when the last byte has left the port. The library does not touch a pin for this. The
sketch writes a function and gives it to `poll()`:

    void direction(bool send) { digitalWrite(2, send); }
    // or, on an AVR, without digitalWrite:
    void direction(bool send) { if (send) PORTD |= _BV(2); else PORTD &= ~_BV(2); }

    void loop() { modbus.poll(direction); }

`poll(direction)` calls it with true, writes the answer, calls `flush()` on the stream, which
on a serial port waits until the last byte is sent, and calls it with false. It is not called
when nothing is answered. `poll()` without it is as before and does not flush. Both endpoints
have it. The sketch makes the pin an output.

Six ways were measured on an Uno with map 1 in RTU, in bytes of flash over the sketch without
RS-485 (RAM in the last column):

| Way | Not used | Used, port register | Used, `digitalWrite`, new to the sketch | Used, `digitalWrite`, in the sketch already | RAM |
|---|---|---|---|---|---|
| Function given to `poll()` | 0 | 28 | 312 | 34 | 0 |
| Function kept in the endpoint | 72 | 98 | 362 | 90 | 2 |
| Pin number in the library | 292 | - | 360 | 72 | 1 |
| A `Stream` around the port | 22 | 242 | 578 | not measured | 33 |

- A pin number in the library, the usual way, links `digitalWrite` and `pinMode` into every
  sketch that has the endpoint, with RS-485 or without.
- Writing the port register inside the library would tie it to one family of chips.
- With a function the sketch decides: `digitalWrite` where the sketch has it anyway, the
  register where it does not. It also serves a transceiver with two pins or the other
  polarity.
- With ASCII the function costs 44 bytes with the port register.
- The library has no ready-made function for the common case: it would be two lines.
- How it is free when not used differs between the endpoints. `ModbusRtu` has the sending in
  the two `poll()` functions in its header, so the one a sketch does not call is not there.
  `ModbusAscii` has one body that takes the function, and with `poll()` alone the compiler
  sees that it is always null; that rests on AVR builds being optimised as a whole, which the
  Arduino IDE and PlatformIO do. Doing ASCII the first way cost 16 bytes in every sketch.

Not tested: a real RS-485 line. The unit tests show when the function is called, on the
desktop and on a Mega; that the timing suits a transceiver and a second node is unproven.
