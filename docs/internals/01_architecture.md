# Architecture

lxr-vst ports the LXR-02 sound engine and sequencer from the STM32 firmware to a desktop audio plugin. So far the repo only holds the firmware reference ([`lxr-desktop-app-main/`](../../lxr-desktop-app-main/README.md)). No plugin code exists yet.

## Overview

The firmware runs on an STM32F765 (Cortex-M7, 216 MHz). An I2S DMA interrupt renders audio in blocks of 64 samples (`OUTPUT_DMA_SIZE` with `USE_BIG_SAMPLE_BUFFER`) at about 44.1 kHz. The sequencer, MIDI and UI run around that interrupt. Only the DSP, sequencer and preset code are useful for a plugin. Everything else drives the hardware.

## Components

Firmware modules, from the CMake library list in the [firmware README](../../lxr-desktop-app-main/README.md):

| Module | Source | Port to plugin? |
| --- | --- | --- |
| `lxr_dsp` | `Core/Src/Soundengine/DSPAudio` | Yes: oscillators, filters, envelopes, voices, FX |
| `lxr_engine` | `Core/Src/Soundengine/*.c` | Partly: block rendering and the FX bus. Not the codec, DMA or trigger out |
| `lxr_sequencer` | `Core/Src/Soundengine/Sequencer` | TODO(maintainer): yes, or does the host's MIDI replace it? |
| `lxr_midi` | `Core/Src/Soundengine/MIDI` | The parameter mapping, maybe. Not the UART |
| `lxr_preset` | `Core/Src/Preset` | TODO(maintainer): only if hardware preset compatibility is a goal |
| `lxr_platform`, `lxr_io`, `lxr_ui`, `stm32f7_hal`, `fatfs`, `usb_midi`, `lxr_usb_app` | various | No: hardware only |

### Plugin

TODO(maintainer): Framework (JUCE, iPlug2, nih-plug, CLAP SDK…), plugin formats (VST3, AU, CLAP), and where its source will live.

## Data flow

TODO(maintainer): Fill in once the plugin exists. Expected path: host MIDI and parameters → engine → voices → mixer → FX bus → host audio buffer.

## Key decisions

- **Keep the firmware source as an unchanged reference** — TODO(maintainer): confirm. It is currently untracked in this repo. Decide whether to vendor it, add it as a git submodule, or keep it outside the repo.

## Constraints & traps

- **The sample rate is fixed at 44140 Hz.** DSP code uses `REAL_FS` (44140 Hz, because the I2S prescaler can't hit 44.1 kHz exactly) and lookup tables tuned for that rate ([`config.h`](../../lxr-desktop-app-main/Core/Inc/Soundengine/config.h)). A plugin runs at the host's rate, so every `REAL_FS` use and every precomputed table has to be rechecked.
- **The block size is fixed at 64 samples.** Amp envelopes and parameter smoothing update once per DMA block (`AMP_EG_SYNC 0`). Hosts send blocks of any size, so either rebuffer into 64-sample blocks or make the per-block code independent of block size.
- **Engine state is global.** It lives in static/global variables placed with `INDTCM`, `INDTCMZ` and `IN_ITCM_RAM` sections. A plugin can have several instances in one process, so the state has to move into a per-instance struct. The section attributes do nothing on a desktop and must be removed.
- **Behaviour is set by compile-time flags.** Many `#define`s in `config.h` change behaviour (`ENABLE_MIX_OSC`, `ENABLE_DRUM_SVF`, `INTERPOLATE_OSC`…). Keep the values the shipping firmware uses unless a change is on purpose.
- **The licence follows the code.** Ported DSP code stays GPL-3.0-only. See [PROJECT.md](../PROJECT.md#licence-and-naming).

## Related

- [Glossary](./00_glossary.md)
- [Testing](./02_testing.md)
