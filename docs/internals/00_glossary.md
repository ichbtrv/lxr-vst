# Glossary

Shared vocabulary for Lexy II. One line per term. This is not a feature index, and it is the only glossary: never add a root `GLOSSARY.md`.

## Terms

- **Firmware copy** — The upstream LXR V2 engine sources in [`engine/firmware/`](../../engine/firmware), kept byte-identical to upstream. _Avoid:_ "our engine code".
- **Firmware reference** — The full upstream firmware project, kept outside this repo (locally in the git-ignored `lxr-desktop-app-main/`). The firmware copy is taken from it.
- **Shim** — Desktop stand-ins for the STM32 HAL, CMSIS, FatFs and the hardware drivers ([`engine/shim/`](../../engine/shim)).
- **Engine** — The firmware copy, the shim and [`engine/host/`](../../engine/host) linked together as `lexy_engine`. Its only API is [`lexy_engine.h`](../../engine/host/lexy_engine.h).
- **Engine rate** — 44140 Hz (`REAL_FS`), the hardware's real sample rate. The engine always runs at this rate.
- **Tick** — The firmware's 0.25 ms time unit (`systick_ticks`, TIM14 on the hardware). Sequencer timing (`seq_deltaT`) is measured in ticks.
- **Card folder** — A copy of the LXR's SD card (project folders `proj00`…), or one project folder as packs ship them (`glo.cfg`, `NN-NAME.snd`, `NN-NAME.pat`). The engine boots from it like the hardware boots from its card.
- **St1 / St2** — The two stereo outputs, named as in the hardware's menu. St1 is the plugin's main bus, St2 the optional aux bus. _Avoid:_ "output 1/2" from the mixer's argument names, which are swapped.
- **Track** — One of the 7 sequencer lanes (`NUM_TRACKS`), each with up to 64 steps.
- **Drum voice** — One of the 3 general-purpose voices (bass drum, tom 1, tom 2), `NUM_DRUM_VOICES` in [`config.h`](../../engine/firmware/Inc/Soundengine/config.h). Snare, cymbal and hi-hat have their own voice files.
- **Kit** — Sound parameters for all voices, one of 64 slots (`NUM_KIT_SLOTS`), loaded by [`presetManager.c`](../../engine/firmware/Src/Preset/presetManager.c).
- **Pattern** — Sequencer step data for all tracks. A **project** on the card holds kits, patterns and songs.
- **Euklid generator** — Generates Euclidean rhythms for a track ([`EuklidGenerator.c`](../../engine/firmware/Src/Soundengine/Sequencer/EuklidGenerator.c)). _Avoid:_ "Euclid" in identifiers.
- **FX bus** — The shared effects: delay, reverb, compressor, distortion, ring modulator ([`FxBus.c`](../../engine/firmware/Src/Soundengine/FxBus.c)).

## Related

- [Architecture](./01_architecture.md)
