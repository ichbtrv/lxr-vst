# Local development

## Prerequisites

- TODO(maintainer): Plugin toolchain (compiler, framework, SDKs) and a test host (DAW or plugin host).
- Optional, only to build the firmware reference: CMake 3.21+, Ninja, the Arm GNU Toolchain (`brew install --cask gcc-arm-embedded` on macOS, not `brew install arm-none-eabi-gcc`) and Python 3. See the [firmware README](../../lxr-desktop-app-main/README.md#building-the-firmware).

## Install

TODO(maintainer): The install command.

## Running

TODO(maintainer): How to build the plugin and load it in a host.

## Seeding data

TODO(maintainer): Where to get kits and patterns for testing (e.g. exported from a hardware SD card).

## Environment variables

Names only. Never commit values. None for the plugin yet. Firmware build only:

| Name | Purpose | Required |
| --- | --- | --- |
| `LXR_CONFIRM_BOOTLOADER_OVERWRITE` | Skips the confirmation for `flash_full` | no, and don't set it |

## Git hooks

After a fresh clone, turn on the repo's git hooks:

```sh
git config core.hooksPath .githooks
```

## Troubleshooting

- Firmware build fails with missing C library headers → you installed Homebrew's `arm-none-eabi-gcc`. Install `--cask gcc-arm-embedded` instead.
