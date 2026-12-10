# Testing

No tests and no plugin code exist yet. The firmware has no test suite.

## Commands

| Command | Use it for |
| --- | --- |
| TODO(maintainer): test command | TODO(maintainer): set up together with the plugin build |
| `cmake --preset release && cmake --build --preset release` (in `lxr-desktop-app-main/`) | Checking that the firmware reference still builds. Needs the Arm GNU toolchain, see [Development](../operations/00_development.md) |

## What to test

- TODO(maintainer): Confirm. Suggested: render the ported DSP offline (voice + kit + fixed MIDI input → buffer) and compare against stored reference renders. This catches unintended sound changes without a host.

## Proving a bug fix

Add a test that fails before the fix and passes after it.

## Async & timing

No sleeps or polling. Drive the engine by calling its render function on fixed buffers, not through a running host.

## Fixtures & test data

TODO(maintainer): Where reference renders and sample kits will live. Copy real data, don't symlink it.

## Related

- [Development setup](../operations/00_development.md)
