# Scripts

There are no script files. Everything goes through CMake and CTest from the repo root.

## Common scripts

| Script | What it does | When to use it |
| --- | --- | --- |
| `cmake -B build -DCMAKE_OSX_ARCHITECTURES=arm64` | Configures, and fetches JUCE on the first run | Once, or after changing CMake files |
| `cmake --build build -j` | Builds the engine, tools and the VST3, AU and Standalone plugins | After every change |
| `ctest --test-dir build --output-on-failure` | Runs the engine tests | Before committing |

## Gotchas

- The first configure downloads JUCE (about a minute). CI caches `build/_deps`.
- Builds don't install the plugins. Artefacts are in `build/plugin/LexyII_artefacts/Release/{VST3,AU,Standalone}`.
- The firmware reference (`lxr-desktop-app-main/`) has its own CMake build for the STM32. Never run its `flash` or `flash_full` targets: they write to real hardware.
