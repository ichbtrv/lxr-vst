# lxr-vst

A software instrument (VST) port of the Erica Synths LXR-02 drum machine, built from the open-source LXR V2 desktop firmware.

## Who it's for

TODO(maintainer): Who will use the plugin (LXR owners who want the same sounds in a DAW? people without the hardware?), and whether kits and patterns must stay compatible with the hardware's SD card files.

## Principles

TODO(maintainer): The few things lxr-vst never compromises on. Candidates to confirm or reject:

- **Sound parity with the hardware.** Does the plugin have to sound the same as the firmware's DSP code, or is it allowed to change?
- **Preset compatibility.** Should kits, patterns and projects load from and save to the hardware's format ([`presetManager.c`](../lxr-desktop-app-main/Core/Src/Preset/presetManager.c))?

## Non-goals

TODO(maintainer): What lxr-vst deliberately does not do. Candidates: the hardware UI (LCD menus, buttons, LEDs), the bootloader and SD card firmware updates, the hardware's clock and trigger jacks.

## Licence and naming

The firmware this port is based on is GPL-3.0-only ([`LICENSE`](../lxr-desktop-app-main/LICENSE), [`NOTICE.md`](../lxr-desktop-app-main/NOTICE.md)). Code derived from it must stay under the GPL-3.0. "Erica Synths", "LXR" and "LXR-02" are Erica Synths trademarks that the GPL does not cover. The firmware README forbids using them for any product or release without written permission, but allows truthful references such as "custom firmware for the Erica Synths LXR-02".

TODO(maintainer): Choose a release name for the plugin, and a plugin framework whose licence works with GPL-3.0.
