/* The plugin's only entry point into the firmware engine.
   The engine is a set of global variables, so there is exactly one engine per process. */
#pragma once
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* The engine renders fixed blocks at the hardware's real sample rate. */
#define LEXY_BLOCK 64
#define LEXY_ENGINE_RATE 44140.0

/* Boots the engine like the hardware does, from card_root: a copy of the LXR's SD card (it
   opens the last used project and the autosaved edits, as the hardware does at power-on) or
   one project folder from a card (glo.cfg, NN-NAME.snd, NN-NAME.pat, any case). NULL or any
   other folder boots with the init kit and empty patterns. Returns 1 if it booted from the
   folder. */
int lexy_engine_init(const char *card_root);
/* Whether a folder is a card copy or a project folder lexy_engine_init can boot from. */
int lexy_engine_is_card(const char *folder);

/* Feeds raw MIDI bytes, as if they arrived on the DIN input. Clock (0xF8) and
   start/continue/stop (0xFA/0xFB/0xFC) drive the sequencer when it is synced to MIDI. */
void lexy_engine_midi(const uint8_t *bytes, int count);

/* Which output jacks have a cable in. Voices routed to an unplugged output fall back the way
   the hardware does. */
void lexy_engine_set_outputs(int main_connected, int aux_connected);

/* 0: internal clock, 2: follow MIDI clock. */
void lexy_engine_set_sync(uint8_t mode);
void lexy_engine_set_bpm(uint16_t bpm);

/* Renders one block of interleaved stereo int16 for output St1 (main) and St2 (aux),
   advancing the engine's clock by LEXY_BLOCK samples. */
void lexy_engine_render(int16_t main_out[LEXY_BLOCK * 2], int16_t aux_out[LEXY_BLOCK * 2]);

/* ---- Editing, for the plugin UI. Not thread safe: call from the thread that renders. ---- */

#define LEXY_TRACKS 7
#define LEXY_PATTERNS 64
#define LEXY_STEPS 64
#define LEXY_KITS 64

/* The track the menu edits and the global MIDI channel plays (the hardware's voice buttons). */
void lexy_engine_select_track(uint8_t track);
/* Plays a track's voice now, like pressing its voice button. */
void lexy_engine_trigger(uint8_t track, uint8_t velocity);
void lexy_engine_toggle_step(uint8_t pattern, uint8_t track, uint8_t step);
void lexy_engine_set_mute(uint8_t track, uint8_t muted);
/* Switches pattern the way the hardware does: at the end of the current bar while running. */
void lexy_engine_select_pattern(uint8_t pattern);
/* Runs the sequencer on its own clock at the kit's tempo, for when no host transport drives it.
   A later MIDI Start from the host switches it back to following the host (set_sync(2)). */
void lexy_engine_play(uint8_t run);
/* Selects the step the step page (menu page 11: velocity, note, probability, flam, shift,
   parameter locks) edits, like holding a step button in the hardware's sequencer mode. */
void lexy_engine_select_step(uint8_t pattern, uint8_t track, uint8_t step);
/* Holds or releases a track's roll, at the roll rate on the Perf page. */
void lexy_engine_roll(uint8_t track, uint8_t on);

typedef struct {
    uint8_t running;
    uint8_t activePattern;
    uint8_t pendingPattern;
    uint16_t bpm;
    int8_t step[LEXY_TRACKS];
    uint8_t muted[LEXY_TRACKS];
    uint8_t length[LEXY_TRACKS];
    uint16_t steps[LEXY_TRACKS][LEXY_STEPS / 16]; /* active pattern, one bit per step, 16 per bar */
    uint8_t velocity[LEXY_TRACKS][LEXY_STEPS];    /* active pattern, 0-127 */
    uint8_t flam[LEXY_TRACKS][LEXY_STEPS];        /* active pattern: 0 off, 1-5 x2 x3 x4 x6 x8 */
    uint8_t kit;                                  /* the kit slot playing */
    char kitNames[LEXY_KITS][9];                  /* as saved on the card, space padded */
} LexyStatus;
void lexy_engine_status(LexyStatus *out);
/* Imports one kit (.snd) or pattern (.pat) file saved by the hardware, through the firmware's
   own loader: a kit replaces the current kit, a pattern the active pattern. The file can have
   any name. These read files: call them with processing stopped. Return 0, changing nothing,
   if the file can't be loaded. */
int lexy_engine_import_kit(const char *path);
int lexy_engine_import_pattern(const char *path);

/* The steps of any pattern, one bit per step, 16 per bar. */
void lexy_engine_steps(uint8_t pattern, uint16_t out[LEXY_TRACKS][LEXY_STEPS / 16]);

/* Parameter values (activeParameters), indexed by the firmware's PAR_* numbers. */
uint16_t lexy_engine_num_params(void);
uint8_t lexy_engine_param(uint16_t param);

/* The whole editable state (kit, globals, all patterns), for saving with a DAW project. */
size_t lexy_engine_state_size(void);
void lexy_engine_save_state(uint8_t *out);
/* Returns 0 if the data is from an incompatible build. */
int lexy_engine_load_state(const uint8_t *data, size_t size);

#ifdef __cplusplus
}
#endif
