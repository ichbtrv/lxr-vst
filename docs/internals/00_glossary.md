# Glossary

Shared vocabulary for lxr-vst. One line per term. This is not a feature index, and it is the only glossary: never add a root `GLOSSARY.md`.

## Terms

- **Firmware** — The upstream LXR V2 desktop firmware source in [`lxr-desktop-app-main/`](../../lxr-desktop-app-main/README.md). This is the reference the plugin is ported from. _Avoid:_ "app" (the folder name says desktop-app, but it is firmware for the STM32).
- **Track** — One of the 7 sequencer lanes (`NUM_TRACKS`, [`sequencer.h`](../../lxr-desktop-app-main/Core/Inc/Soundengine/Sequencer/sequencer.h)), each with up to 64 steps (`NUM_STEPS`).
- **Drum voice** — One of the 3 general-purpose oscillator voices (bass drum, tom 1, tom 2), `NUM_DRUM_VOICES` in [`config.h`](../../lxr-desktop-app-main/Core/Inc/Soundengine/config.h), implemented in [`DrumVoice.c`](../../lxr-desktop-app-main/Core/Src/Soundengine/DSPAudio/DrumVoice.c). The snare, cymbal and hi-hat voices have their own files next to it.
- **Kit** — A set of sound parameters for all voices, loaded and saved by [`presetManager.c`](../../lxr-desktop-app-main/Core/Src/Preset/presetManager.c). The default kit is in [`initKit.c`](../../lxr-desktop-app-main/Core/Src/Preset/initKit.c).
- **Pattern** — Sequencer step data for the tracks. Saved alongside kits in a **project** on the SD card.
- **Euklid generator** — Generates Euclidean rhythms for a track ([`EuklidGenerator.c`](../../lxr-desktop-app-main/Core/Src/Soundengine/Sequencer/EuklidGenerator.c)). _Avoid:_ "Euclid" in code identifiers, because the firmware spells it Euklid.
- **FX bus** — The shared effects: delay, reverb, compressor, distortion, ring modulator ([`FxBus.c`](../../lxr-desktop-app-main/Core/Src/Soundengine/FxBus.c), [`DSPAudio/FX/`](../../lxr-desktop-app-main/Core/Src/Soundengine/DSPAudio/FX)).

TODO(maintainer): Add plugin-side terms (plugin, host, parameter IDs) once the plugin code exists.

## Related

- [Architecture](./01_architecture.md)
