# Testing

Tests live with the engine and run through CTest. CI runs them on every push and pull request.

## Commands

| Command | Use it for |
| --- | --- |
| `ctest --test-dir build --output-on-failure` | All tests, after a build |
| `ctest --test-dir build -R sequencer` | One test by name |
| `build/engine/lexy_render out.wav [card folder]` | Rendering notes to a WAV file to listen to the engine |

## What to test

- **The engine through its C API** ([`lexy_engine.h`](../../engine/host/lexy_engine.h), [`menu_bridge.h`](../../engine/host/menu_bridge.h)): rendering, MIDI, sync, and the editing the UI does (steps, parameters, saved state). Tests are small C programs in [`engine/tools/`](../../engine/tools), registered with `add_test` in [`engine/CMakeLists.txt`](../../engine/CMakeLists.txt).
- **Not the firmware's internals** one function at a time. The firmware copy is upstream code. Test what the plugin relies on.
- The UI is type-checked by its build (`tsc --noEmit` runs before `vite build`). Check how it looks and behaves in the Standalone app.
- Plugin logic that doesn't need JUCE lives in plain headers and gets a test next to it, as [`HostClockTest.cpp`](../../plugin/HostClockTest.cpp) does for the host transport clock.
- The plugin wrapper is checked by building it and loading it in a host. TODO(maintainer): add `auval -v aumu Lxy2 Ichb` or pluginval to CI if wrapper bugs show up.

## Proving a bug fix

Add a test that fails before the fix and passes after it.

## Async & timing

No sleeps or polling. The engine only moves when it is told to render. Drive time by calling `lexy_engine_render` and feeding MIDI bytes between blocks, as [`lexy_sync_test.c`](../../engine/tools/lexy_sync_test.c) does.

## Fixtures & test data

None checked in. [`lexy_card_test.c`](../../engine/tools/lexy_card_test.c) and [`lexy_edit_test.c`](../../engine/tools/lexy_edit_test.c) write card layouts, kit files and pattern files in the hardware's formats into a temp folder. Don't commit kits from third-party packs: their licences don't cover this repo.

## Related

- [Development setup](../operations/00_development.md)
