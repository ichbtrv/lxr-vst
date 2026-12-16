# Lexy II

Play the LXR-02's drum engine in your DAW, with its own sounds, kits and patterns.

## Getting started

1. Download the VST3 or AU zip from the latest GitHub release and unzip it.
2. Move `Lexy II.vst3` to `~/Library/Audio/Plug-Ins/VST3/`, or `Lexy II.component` to `~/Library/Audio/Plug-Ins/Components/`.
3. Run `xattr -dr com.apple.quarantine` on the bundle once, because the build isn't notarized.
4. Add Lexy II to an instrument track.

## Guides

- **Build a beat.** Click steps in the grid to turn them on. Each row is a voice; the bar buttons switch between the four 16-step bars of a pattern. Steps past a track's length are dimmed. **M** mutes a track.
- **Hear a voice.** Click a track's name. It plays the voice and selects it for editing.
- **Shape the sound.** The panel under the grid shows the selected voice's pages, as on the hardware (Osc, Amp, Mod, FM, Trans, Filter, LFO, Mix). Drag a value up or down or scroll over it; hold Shift for fine steps. Click a named value (a waveform, a filter type) to step through its choices. FX, Perf, Euklid and Global settings are on the right.
- **Play.** In a DAW, press play in the host: the sequencer follows the host's tempo and starts and stops with it. Start on a bar line, because it always starts from step 1. In the Standalone app, or with the host stopped, use **Play** in the header. It runs at the kit's tempo (Global → Tempo).
- **Switch patterns.** Click the pattern number in the header and pick another of the 64. While playing it switches at the end of the bar.
- **It's saved with your project.** Your kit edits and patterns are stored in the DAW session.
- **Play voices from MIDI.** Notes and CCs work as on the hardware's MIDI input. With the init settings, all voices listen on channel 1 and all of them play together on note 48, as on a hardware unit booted without a card.
- **Use your kits and patterns.** Copy your SD card to a folder and pick it with Card → "Load card folder…". It plays the card's first project (PROJ00), as the hardware does when it powers on. You can also pick one project folder, like the ones in kit packs: the folder with GLO.CFG and the .SND and .PAT files. "Start over with the init kit" goes back to the init kit with empty patterns. You don't need a card: everything can be made in the plugin.
- **Switch kits.** Click **Kit** in the header and pick one of the 64. A card or project folder fills them with its kits. The pattern playing remembers the kit, and with the Global pattern mode on auto (the default), each pattern brings its kit back when it plays. Like on the hardware, switching kits drops sound edits you haven't saved.
- **Bring in one kit or pattern.** Card → "Import kit into current kit…" loads a `.snd` file from any card copy over the kit you're playing. "Import pattern into active pattern…" loads a `.pat` file over the pattern in the grid. To keep the pattern you have, switch to an empty one first.
- **Use the second output.** Enable the St2 output bus in your host. Voices routed to St2 (Mix → AudioOut) come out there; while St2 is off they fall back to St1, as with an unplugged jack.

## FAQ

**Why is the second instance silent?**
The engine can only run once per process. Use one instance per project, or a host that runs each plugin in its own process.
