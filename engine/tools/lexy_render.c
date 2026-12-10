/* Renders the engine offline to a WAV file: lexy_render <out.wav> [card folder]
   Plays each MIDI note 36..47 and 48 on channel 1, one per half second, at the engine rate. */
#include "lexy_engine.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void put32(FILE *f, uint32_t v) { fwrite(&v, 4, 1, f); }
static void put16(FILE *f, uint16_t v) { fwrite(&v, 2, 1, f); }

int main(int argc, char **argv)
{
    if (argc < 2) { fprintf(stderr, "usage: lexy_render out.wav [card]\n"); return 2; }
    lexy_engine_init(argc > 2 ? argv[2] : NULL);
    lexy_engine_set_outputs(1, 0);

    const int seconds = 8;
    const int blocks = (int)(seconds * LEXY_ENGINE_RATE / LEXY_BLOCK);
    int16_t *pcm = calloc((size_t)blocks * LEXY_BLOCK * 2, sizeof(int16_t));
    int16_t aux[LEXY_BLOCK * 2];
    const int blocksPerHit = (int)(0.5 * LEXY_ENGINE_RATE / LEXY_BLOCK);
    double peak = 0;
    for (int b = 0; b < blocks; b++) {
        if (b % blocksPerHit == 0) {
            int hit = b / blocksPerHit;
            uint8_t on[3] = {0x90, (uint8_t)(36 + hit), 100};
            lexy_engine_midi(on, 3);
        }
        lexy_engine_render(&pcm[b * LEXY_BLOCK * 2], aux);
        for (int i = 0; i < LEXY_BLOCK * 2; i++) {
            double v = abs(pcm[b * LEXY_BLOCK * 2 + i]);
            if (v > peak) peak = v;
        }
    }

    FILE *f = fopen(argv[1], "wb");
    if (!f) { perror(argv[1]); return 1; }
    uint32_t dataBytes = (uint32_t)blocks * LEXY_BLOCK * 4;
    fwrite("RIFF", 1, 4, f); put32(f, 36 + dataBytes); fwrite("WAVEfmt ", 1, 8, f);
    put32(f, 16); put16(f, 1); put16(f, 2); put32(f, 44140); put32(f, 44140 * 4); put16(f, 4); put16(f, 16);
    fwrite("data", 1, 4, f); put32(f, dataBytes);
    fwrite(pcm, 1, dataBytes, f);
    fclose(f);
    printf("peak %.0f\n", peak);
    return peak > 0 ? 0 : 1;
}
