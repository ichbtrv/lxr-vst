# Architecture

Lexy II runs the LXR-02 firmware's sound engine, sequencer and preset code, unchanged, inside a JUCE plugin. Desktop stand-ins replace the STM32 hardware around it.

## Overview

```
host MIDI + transport ─► plugin/ (JUCE) ─► engine/host/lexy_engine.c ─► engine/firmware/ (unchanged)
ui/ (web view) ─────────►   │  resample 44140 Hz → host rate        ▲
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
- `hardware_stubs.c` replaces the LCD, LEDs, buttons, faders (always fully up), UART, USB and trigger jacks. The hardware RNG becomes a fixed-seed xorshift, so renders are repeatable. Like the LXR-02's `Uart.c`, `uart_sendFrontpanelByte` feeds the sequencer's replies straight back into `frontPanel_parseData`: front panel and sound engine are one chip.

### Host layer — [`engine/host/`](../../engine/host)

[`lexy_engine.c`](../../engine/host/lexy_engine.c) boots the engine like `main()` does: from a card copy it opens the last used project (`proj.idx`, else `proj00`) with the firmware's `preset_loadProject`, then restores the kit and pattern the hardware autosaved in `/tmp`. If that project has no `prj.nfo`, the hardware stays empty; the plugin plays `proj00` instead. A single project folder (how packs ship) is loaded directly, without autosaved edits. Any other folder is refused, and no folder means the init kit. It renders one 64-sample block at a time, stepping the 4 kHz tick clock and calling `seq_tick()` once per tick, like the hardware's timer interrupts. Raw MIDI bytes go through `midiParser_parseUartData`, the same path as the DIN input.

The editing API (steps, mutes, patterns, kits, track select, saved state) calls the same sequencer and preset functions the front panel reaches. Selecting a step for the step page (menu page 11) and holding a roll send the front panel's own `SEQ_CC` messages through `frontPanel_sendData`. Importing a kit or pattern file copies it into an empty temp folder under the target slot's name (`NN-IMPORT.snd`), points the shim's card root there for one `preset_loadDrumsetSD` / `preset_loadPatternSD`, and points it back. The file format stays the firmware's. Two files compile firmware sources by `#include` to reach their `static` state:

- [`menu_bridge.c`](../../engine/host/menu_bridge.c) includes `menu/menu.c`. It exposes the menu's page table (`menuPages`), labels and value formatting, changes parameters through `menu_encoderChangeParameter`, and switches kits with the Load page's own steps. Ranges, clamps and side effects then match the hardware's encoder.
- [`sequencer_bridge.c`](../../engine/host/sequencer_bridge.c) includes `Sequencer/sequencer.c` to read each track's step position.

### Plugin — [`plugin/`](../../plugin)

[`PluginProcessor.cpp`](../../plugin/PluginProcessor.cpp) owns the engine:

- It renders engine blocks into a FIFO and resamples them to the host rate with a windowed-sinc interpolator per channel.
- Host MIDI and generated MIDI clock are timestamped in engine samples and applied before the engine block that covers them.
- The host transport becomes MIDI Start/Stop plus one clock per 1/24 quarter note at the host's PPQ position. The engine boots with sync set to MIDI (mode 2).
- [`HostClock.h`](../../plugin/HostClock.h) counts clocks on from the previous block rather than deriving each block's clocks from its own PPQ. A host's block start is off from the last block's end by rounding, so a clock on a block boundary was sent twice or not at all. The sequencer steps every 6 clocks, so this drifted against the host (about 1.4 s in 5 minutes at 48 kHz, 120 BPM, 512-sample blocks). Loops and relocations move the count by whole clocks. Some hosts split a buffer into several calls that all report the buffer's start position; a repeated position continues from where the last call ended, otherwise each repeat resent clocks and the pattern ran up to 1.5× fast or stalled.
- The St2 bus is optional. When it is off, the engine is told its jacks are unplugged and falls back to St1, like the hardware.
- Plugin state holds the card folder path and the engine's editable state: the kit's parameter values and the whole pattern set. Loading it reboots the engine and replays the parameters through the firmware, as after loading a kit from the card.
- With no host transport (the Standalone app, or a stopped host) the UI's Play button runs the sequencer on its internal clock at the kit's tempo. A host Start switches it back to MIDI sync.

### Editor — [`ui/`](../../ui), [`PluginEditor.cpp`](../../plugin/PluginEditor.cpp), [`UiBridge.cpp`](../../plugin/UiBridge.cpp)

The editor is a web page (Vite, React, Tailwind, shadcn-style Radix components) in a JUCE `WebBrowserComponent`. CMake builds it with npm, zips `ui/dist` and embeds the zip; the editor serves it from memory. The page talks to the plugin through three native functions: `getModel` (the menu pages, once), `getState` (polled about 30 times a second) and `act`.

- Actions become `EngineCommand`s in a lock-free FIFO, applied on the audio thread before the next engine block. The UI never calls the engine directly.
- After each engine block the audio thread copies status and parameter values into a triple buffer. `getState` reads the newest copy and formats the value texts on the message thread.
- The parameter pages are generated from the firmware's `menuPages`, so labels, ranges and value texts are the hardware's.

## Data flow

1. The host calls `processBlock`. The transport adds Start/Stop and clock bytes, and host MIDI events are added; all are timestamped at engine rate.
2. While the FIFO holds fewer samples than the resampler needs, the processor applies the due events and renders one engine block (St1 and St2, int16).
3. Four interpolators consume the FIFO and write St1 (and St2 if enabled) to the host buffers.

## Key decisions

- **Compile the firmware unchanged behind a shim** — keeps the sound identical and makes upstream updates a copy. See [ADR 0001](./adr/0001-compile-firmware-unchanged.md).
- **Run at 44140 Hz and resample** — the DSP and its tables assume `REAL_FS`. Resampling keeps pitch, envelopes and filters as on the hardware at any host rate.
- **Follow the host with generated MIDI clock** — reuses the firmware's own external-sync code instead of writing a second sequencer clock.
- **A web UI in the plugin** — the design is a web stack (shadcn, Tailwind), and JUCE's `WebBrowserComponent` hosts it in all three formats without a second toolkit.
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

- **Don't list `menu/menu.c` or `Sequencer/sequencer.c` in CMake.** The bridges include them; listing them too duplicates every symbol.
- **Saved state is tied to the firmware build.** It is raw `activeParameters` plus `seq_patternSet`, checked by size. If a firmware update changes either, old sessions load with the init kit instead of garbage.
- **The step page needs the sequencer's replies.** Selecting a step asks the sequencer for its velocity, note, probability, flam and shift, and the answer is what the menu edits from. If `uart_sendFrontpanelByte` drops bytes again, the step page edits from stale values.
- **Card files have FAT names.** Cards and packs use upper-case names (`00-LAMBO.SND`, `GLO.CFG`) while the firmware asks for lower case. The shim matches names ignoring case, as FatFs does; keep it that way.
- **A loaded kit takes about 0.36 s to reach the voices.** The firmware sends one parameter per audio block. The host layer finishes this before returning from booting or loading saved state (`settle_parameters`); switching kits while playing keeps the hardware's behaviour.
- **Saved state doesn't record the active pattern.** Sessions open on the first pattern, even if the card's autosave booted into another.
- **The jack switches are defined in `main.h`.** St2 is on PB4 and PB6; the comment in `mixer.c` lists older pins. Use the `switch_*_Pin` names.
- **Don't add `-ffast-math`.** The hardware build uses it, but on Apple Silicon it moves the output further from an emulated Cortex-M7 build. One known difference stays: at extreme resonance and cutoff the filter can become NaN. The firmware's rescue (`removeMaliciousSample`) works here, while GCC's fast-math removes it, so the hardware build mutes that voice until its next hit.
- **Pattern edits are dropped on a pattern change.** Like the hardware, switching patterns restores the outgoing pattern from `patternBackupBuffer` ("discarding unsaved changes"). Anything that should stick in the active pattern (loading, importing) must call `seq_copyPatternToBackupBuffer`.
- **The UI's step grid shows the active pattern.** Picking a pattern queues it like the hardware does, switching at the end of the bar while running.

## Related

- [Glossary](./00_glossary.md)
- [Testing](./02_testing.md)
