/* The sequencer must follow MIDI clock: Start arms it, clocks at 120 BPM run it at 120 BPM,
   Stop stops it. This is the path the plugin uses to follow the host transport. */
#include "lexy_engine.h"
#include <stdio.h>

uint8_t seq_isRunning(void);
uint16_t seq_getBpm(void);
uint8_t seq_getMasterStepCnt(void);

int main(void)
{
    lexy_engine_init(NULL);
    lexy_engine_set_sync(2);
    lexy_engine_set_bpm(90);

    int16_t a[LEXY_BLOCK * 2], b[LEXY_BLOCK * 2];
    const uint8_t start = 0xFA, clock = 0xF8, stop = 0xFC;
    const double samplesPerClock = LEXY_ENGINE_RATE * 60.0 / (120.0 * 24.0);

    lexy_engine_midi(&start, 1);
    double nextClock = 0;
    long sample = 0;
    uint8_t stepsAtStart = seq_getMasterStepCnt();
    for (int block = 0; block < (int)(4 * LEXY_ENGINE_RATE / LEXY_BLOCK); block++) {
        while (nextClock < sample + LEXY_BLOCK) {
            lexy_engine_midi(&clock, 1);
            nextClock += samplesPerClock;
        }
        lexy_engine_render(a, b);
        sample += LEXY_BLOCK;
    }
    int running = seq_isRunning();
    unsigned bpm = seq_getBpm();
    unsigned steps = (uint8_t)(seq_getMasterStepCnt() - stepsAtStart);
    lexy_engine_midi(&stop, 1);
    int stopped = !seq_isRunning();

    printf("running=%d bpm=%u steps=%u stopped=%d\n", running, bpm, steps, stopped);
    /* 4 s at 120 BPM is 8 beats = 32 sixteenth steps. */
    return running && bpm >= 119 && bpm <= 121 && steps >= 31 && steps <= 33 && stopped ? 0 : 1;
}
