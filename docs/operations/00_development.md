# Local development

## Prerequisites

- An Apple Silicon Mac with the Xcode Command Line Tools (`xcode-select --install`). Full Xcode is not needed.
- CMake 3.22 or newer (`brew install cmake`).
- A plugin host for manual checks, or the Standalone app the build produces.

## Install

```sh
cmake -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES=arm64
```

## Running

```sh
cmake --build build -j
open "build/plugin/LexyII_artefacts/Release/Standalone/Lexy II.app"
```

To load the plugin in a DAW, copy `Lexy II.vst3` to `~/Library/Audio/Plug-Ins/VST3/` or `Lexy II.component` to `~/Library/Audio/Plug-Ins/Components/`, then rescan in the host. Check the AU with `auval -v aumu Lxy2 Ichb`.

## Seeding data

Copy the LXR's SD card (or one project from it) to a folder, then pick that folder with "Choose card folder..." in the plugin. Use a copy: the firmware's preset code can write to the card folder (globals, temp files), just as it writes to the SD card.

## Environment variables

None.

## Git hooks

After a fresh clone, turn on the repo's git hooks:

```sh
git config core.hooksPath .githooks
```

## Troubleshooting

- A DAW shows a second Lexy II instance as silent → the engine is single-instance per process. Use one instance, or a host that runs plugins in separate processes.
- The pattern starts in the wrong place → start host playback on a bar line. The firmware ignores Song Position Pointer.
- macOS blocks a downloaded release → the builds are only ad-hoc signed. Run `xattr -dr com.apple.quarantine <bundle>` once.
