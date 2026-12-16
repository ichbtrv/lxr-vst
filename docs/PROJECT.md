# Lexy II

A personal drum machine plugin (VST3, AU, Standalone) built from the LXR-02 desktop firmware.

## Who it's for

Just the maintainer. There is no audience to support, no installer, and no notarization. Releases exist so builds can be downloaded, not to distribute the plugin.

## Principles

### 1. Sound like the hardware

The firmware's engine code is compiled unchanged. Anything that differs from the hardware goes in the shim or the host layer ([`engine/`](../engine)), never in a patch to the firmware copy. This rules out "improving" the DSP, retuning it for other sample rates, or porting it to C++.

### 2. Read the hardware's files

Kits, patterns, songs and globals load from a folder laid out like the LXR's SD card, through the firmware's own preset code. Don't invent a separate preset format for anything the card format already covers.

### 3. Follow the host

Notes and CCs from the host reach the engine the same way DIN MIDI does. The sequencer follows the host's tempo and start/stop through generated MIDI clock, the same way the hardware follows an external clock.

## Non-goals

- The hardware UI (LCD menus, buttons, LEDs, encoder) and a plugin editor that copies it.
- Windows and Linux builds, Intel Macs, notarization and installers.
- More than one engine per process (see [architecture](./internals/01_architecture.md#constraints--traps)).
- The bootloader, firmware updates and the hardware's clock and trigger jacks.

## Licence and naming

The firmware is GPL-3.0-only ([`engine/firmware/LICENSE`](../engine/firmware/LICENSE), [`NOTICE.md`](../engine/firmware/NOTICE.md)), so this project is too. "Erica Synths", "LXR" and "LXR-02" are Erica Synths trademarks that the GPL does not cover. The plugin is called Lexy II and never uses those names as its own. Truthful references like "built from the LXR-02 firmware" are fine.
