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

/* Boots the engine like the hardware does. card_root is a folder laid out like the
   LXR's SD card; NULL or a folder without glo.cfg boots with the init kit and empty patterns. */
void lexy_engine_init(const char *card_root);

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

typedef struct {
    uint8_t running;
    uint8_t activePattern;
    uint8_t pendingPattern;
    uint16_t bpm;
    int8_t step[LEXY_TRACKS];
    uint8_t muted[LEXY_TRACKS];
    uint8_t length[LEXY_TRACKS];
    uint16_t steps[LEXY_TRACKS][LEXY_STEPS / 16]; /* active pattern, one bit per step, 16 per bar */
} LexyStatus;
void lexy_engine_status(LexyStatus *out);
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
