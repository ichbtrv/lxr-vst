# Architecture

Lexy II runs the LXR-02 firmware's sound engine, sequencer and preset code, unchanged, inside a JUCE plugin. Desktop stand-ins replace the STM32 hardware around it.

## Overview

```
host MIDI + transport ─► plugin/ (JUCE) ─► engine/host/lexy_engine.c ─► engine/firmware/ (unchanged)
                          resample 44140 Hz → host rate        ▲
                                                     engine/shim/ (HAL, FatFs, drivers)
```

## Components

### Firmware copy — [`engine/firmware/`](../../engine/firmware)

Upstream `Core/Inc` plus the `Core/Src` files the engine compiles. Never edited. Hardware-only sources (main, LCD, buttons, codec, UART, USB) are left out; [`engine/CMakeLists.txt`](../../engine/CMakeLists.txt) lists the compiled files.

### Shim — [`engine/shim/`](../../engine/shim)

Makes the firmware compile and run on macOS without touching it:

- `desktop_prelude.h` is force-included into every firmware file. It turns the TCM `section` attributes into no-ops.
- `stm32f7xx_hal.h` holds the HAL types, CMSIS intrinsics (`__SSAT`, `__PKHBT`, `__QADD16`, `__CLZ`) and register blocks the engine touches.
- `ff.h` / `ff_stdio.c` implement the FatFs calls the preset code uses on top of stdio, rooted at the card folder.
- `hardware_stubs.c` replaces the LCD, LEDs, buttons, faders (always fully up), UART, USB and trigger jacks. The hardware RNG becomes a fixed-seed xorshift, so renders are repeatable.

### Host layer — [`engine/host/`](../../engine/host)

[`lexy_engine.c`](../../engine/host/lexy_engine.c) boots the engine like `main()` does (from the card folder, or with the init kit when there is none). It renders one 64-sample block at a time, stepping the 4 kHz tick clock and calling `seq_tick()` once per tick, like the hardware's timer interrupts. Raw MIDI bytes go through `midiParser_parseUartData`, the same path as the DIN input.

### Plugin — [`plugin/`](../../plugin)

[`PluginProcessor.cpp`](../../plugin/PluginProcessor.cpp) owns the engine:

- It renders engine blocks into a FIFO and resamples them to the host rate with a windowed-sinc interpolator per channel.
- Host MIDI and generated MIDI clock are timestamped in engine samples and applied before the engine block that covers them.
- The host transport becomes MIDI Start/Stop plus one clock per 1/24 quarter note at the host's PPQ position. The engine boots with sync set to MIDI (mode 2).
- The St2 bus is optional. When it is off, the engine is told its jacks are unplugged and falls back to St1, like the hardware.
- Plugin state holds only the card folder path.

The editor is a status line and a card-folder chooser.

## Data flow

1. The host calls `processBlock`. The transport adds Start/Stop and clock bytes, and host MIDI events are added; all are timestamped at engine rate.
2. While the FIFO holds fewer samples than the resampler needs, the processor applies the due events and renders one engine block (St1 and St2, int16).
3. Four interpolators consume the FIFO and write St1 (and St2 if enabled) to the host buffers.

## Key decisions

- **Compile the firmware unchanged behind a shim** — keeps the sound identical and makes upstream updates a copy. See [ADR 0001](./adr/0001-compile-firmware-unchanged.md).
- **Run at 44140 Hz and resample** — the DSP and its tables assume `REAL_FS`. Resampling keeps pitch, envelopes and filters as on the hardware at any host rate.
- **Follow the host with generated MIDI clock** — reuses the firmware's own external-sync code instead of writing a second sequencer clock.
- **JUCE** — one CMake project builds VST3, AU and Standalone, and its AGPLv3 licence combines with GPL-3.0. See [ADR 0002](./adr/0002-juce.md).

## Constraints & traps

- **One engine per process.** All engine state is global C. The first plugin instance owns it; later instances in the same process are silent and say so in their editor. Hosts that run each plugin in its own process are fine.
- **Timing resolution is one engine block** (64 samples, about 1.45 ms), as on the hardware. Events are never early, at most one block late.
- **The sequencer always starts from step 1.** The firmware ignores Song Position Pointer (a TODO upstream), so starting the host mid-bar starts the pattern mid-bar. Start playback on a bar line.
- **Tempo is measured from the clock**, truncated to a whole BPM (`sync_calcBpm`), as on the hardware.
- **The hardware tolerates null reads.** Address 0 is readable on the STM32. The host layer points unmapped `parameterArray` entries at a dummy, and sets `morphParameters` when booting without a card. If a new firmware version crashes on a null read, fix it in the host layer the same way.
- **The mixer's buffer arguments are swapped.** `mixer_calcNextSampleBlock(output, output2)` writes St1 to `output2`.
- **Apple Silicon only.** The firmware converts negative floats to unsigned ints, which is undefined in C. ARM (the STM32 and Apple Silicon) saturates them to 0, while x86 wraps them. An Intel or Windows build would sound different.
- **Unaligned 32-bit access.** The mixer and FX bus read stereo pairs as `int32_t` through `int16_t` pointers. That works on ARM64. Don't turn on sanitizers that trap on it in CI.

## Related

- [Glossary](./00_glossary.md)
- [Testing](./02_testing.md)
