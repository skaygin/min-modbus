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
