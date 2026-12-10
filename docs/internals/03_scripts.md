# Scripts

Repo scripts worth knowing: package scripts, Makefile or justfile targets, and anything in a scripts folder.

## Common scripts

Only the firmware reference has a build so far ([firmware README](../../lxr-desktop-app-main/README.md)). Run these from `lxr-desktop-app-main/`:

| Script | What it does | When to use it |
| --- | --- | --- |
| `cmake --preset release` then `cmake --build --preset release` | Builds the firmware and the SD card update file `build/release/LXR_V2_V<version>.img` | Checking the reference still compiles |
| `cmake --preset debug` | Debug build (`-O3 -g3`) in `build/debug/` | Firmware debugging |
| `--target flash` | Flashes the firmware over ST-Link with OpenOCD | Only with hardware and a debug probe |

TODO(maintainer): Add the plugin build once it exists.

## Gotchas

- **`--target flash_full` overwrites the bootloader on real hardware.** If it is interrupted, the device can only be recovered with a debug probe. The port never needs it.
- After switching compilers, delete `lxr-desktop-app-main/build`, because the build folder keeps using the compiler it was first configured with.
