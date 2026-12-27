# Lexy II

A personal VST3/AU drum machine plugin for Apple Silicon Macs, built from the open-source LXR-02 desktop firmware. The firmware's engine is compiled unchanged, so it sounds like the hardware and reads the hardware's own kits and patterns.

![Lexy II: the step grid with seven voices, the selected voice's sound pages below it, and the step, FX, performance, Euclid and global settings on the right](docs/user/images/main.png)

- Seven voices, a 64-step sequencer per track and 64 patterns, all edited in the plugin.
- Follows the host's tempo and transport, or runs on its own clock in the Standalone app.
- Loads kits and patterns from a copy of the LXR's SD card or from one project folder.
- Kit edits and patterns are saved with your DAW project.
- VST3, AU and Standalone, Apple Silicon only.

## Docs

- Using it: [`docs/user/README.md`](docs/user/README.md)
- Building it: [`docs/operations/00_development.md`](docs/operations/00_development.md)
- How it works: [`docs/internals/01_architecture.md`](docs/internals/01_architecture.md)

## Licence

Licensed under GPL-3.0-only, like the firmware it is built from ([`engine/firmware/LICENSE`](engine/firmware/LICENSE)). The plugin builds also include [JUCE](https://juce.com), used under the [AGPLv3](licenses/AGPL-3.0.txt). "Erica Synths", "LXR" and "LXR-02" are trademarks of Erica Synths. This project is not affiliated with or endorsed by Erica Synths.
