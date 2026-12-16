# 0001. Compile the firmware unchanged behind a shim

Status: accepted

## Context

The plugin has to sound as close to the LXR-02 as possible and read its SD card files. The firmware is about 30k lines of C written for an STM32F765: global state, HAL calls, CMSIS intrinsics, FatFs, and hardware drivers mixed into the engine code.

## Decision

Copy the engine sources from upstream byte-for-byte into `engine/firmware/` and compile them on desktop. Everything the hardware provides comes from `engine/shim/` (headers and stubs) and `engine/host/` (boot sequence, clock and render loop). Firmware files are never edited.

## Consequences

- The DSP, sequencer, MIDI map and preset format are the hardware's own code. Updating to a new firmware release means copying the files again and fixing whatever no longer links.
- The engine is global state, so there is one engine per process.
- Hardware assumptions that don't hold on desktop (null reads, unaligned access, ARM float conversion) have to be handled in the shim or host layer, or accepted and documented. They can't be fixed at the source.
