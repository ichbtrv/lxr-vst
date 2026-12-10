# Lexy II

Play the LXR-02's drum engine in your DAW, with its own sounds, kits and patterns.

## Getting started

1. Download the VST3 or AU zip from the latest GitHub release and unzip it.
2. Move `Lexy II.vst3` to `~/Library/Audio/Plug-Ins/VST3/`, or `Lexy II.component` to `~/Library/Audio/Plug-Ins/Components/`.
3. Run `xattr -dr com.apple.quarantine` on the bundle once, because the build isn't notarized.
4. Add Lexy II to an instrument track.

## Guides

- **Play voices from MIDI.** Notes and CCs work as on the hardware's MIDI input. With the init settings, all voices listen on channel 1 and all of them play together on note 48, as on a hardware unit booted without a card. A card folder brings its own MIDI channel and note settings.
- **Use your kits and patterns.** Copy your SD card to a folder and choose it with "Choose card folder...". "Use init kit" goes back to the init kit with empty patterns.
- **Run the sequencer.** Press play in the host. The sequencer follows the host's tempo and starts and stops with it. Start on a bar line, because it always starts from step 1.
- **Use the second output.** Enable the St2 output bus in your host. Voices routed to St2 on the hardware come out there; while St2 is off they fall back to St1, as with an unplugged jack.

## FAQ

**Why is the second instance silent?**
The engine can only run once per process. Use one instance per project, or a host that runs each plugin in its own process.
