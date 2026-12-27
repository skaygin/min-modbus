# Versions

MinModbus versions are `MAJOR.MINOR.PATCH`, after [semantic versioning](https://semver.org/).
This page says what a version number promises. The list of what is covered is completed with
the public interface once there is one.

## What the promise covers

The public interface, once it exists: the header names, everything documented in the README, the
guide and the API pages, the build flags, and the supported platforms and cores. What goes over
the wire is the Modbus protocol itself; a change in which function codes, exception codes or
optional features are answered is a change to the interface.

Not covered: internal files a sketch does not include itself, anything marked internal, the
examples, `legacy/`, `extras/`, the tests, and exact flash and RAM numbers.

## Below 1.0.0 (now)

- 0.x means: the public interface is not yet promised.
- A new **0.MINOR** version may break a sketch. The changelog says what to change.
- A new **0.x.PATCH** version is fixes only: a sketch that built and worked keeps building and
  working.
- After 0.9 comes 0.10 if another breaking round is needed. 0.10 is not 1.0.
- Nothing is released yet. The manifests say 0.0.0, and the first release will be 0.1.0 or later,
  at the owner's choice.

### What the first release is

The first published version has all three transports (ASCII, RTU and TCP) and builds for AVR and
ESP32. It is a 0.x version because the interface has not yet been proven by use.

### When it becomes 1.0.0

All of these:

1. Every example in `examples/` has been run on an Uno or Mega and on one ESP32, and each
   transport has been run on a board against a client that is not our own code.
2. The library has been used in at least one real firmware project.
3. A 0.x version has been public for about three months and no report or own use has asked for a
   change to the public interface. If one is needed, it goes into the next 0.MINOR version and
   the three months start again.
4. README, guide and API pages describe everything covered by the promise.

Drafts in `extras/` do not block 1.0.0.

## From 1.0.0 on

- **PATCH**: bug fixes only. Size may change by a few bytes when a fix needs it; the changelog
  says how much.
- **MINOR**: new things that an existing sketch does not have to use. An unchanged sketch still
  builds and behaves the same, and does not grow unless the changelog says so and why.
- **MAJOR**: anything that can break an existing sketch or a client talking to it: a renamed or
  removed name, a changed parameter order, a changed default of a build flag, a platform or core
  no longer supported, a size increase that every sketch pays.
- A name is removed only in a MAJOR version, and only after it was marked deprecated in an
  earlier release.

## How versions are published

- The version is written in four places: `library.properties`, `library.json`, the macros
  `MINMODBUS_VERSION_*` in `src/modbus/ModbusVersion.h`, and the newest dated heading of the
  changelog. CI checks that they agree. On `main` they hold the last released version and change
  only in the release pull request.
- The git tag is `v` and the version, for example `v0.1.0`.
- A published version is never changed. A mistake is fixed by the next patch version.
- There are no pre-release versions (`-rc`, `-beta`) in the registries.
- In PlatformIO, a range such as `^0.1.0` gets 0.1.x only; after 1.0, `^1.0.0` gets every 1.x.
- The steps of a release are in [RELEASING.md](RELEASING.md).
