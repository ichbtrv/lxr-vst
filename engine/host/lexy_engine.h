/* The plugin's only entry point into the firmware engine.
   The engine is a set of global variables, so there is exactly one engine per process. */
#pragma once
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

#ifdef __cplusplus
}
#endif
