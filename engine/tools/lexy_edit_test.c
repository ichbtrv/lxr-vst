/* The editing API the plugin UI uses: steps play when the sequencer runs, the menu edits
   parameters with the hardware's rules, and saved state restores patterns. */
#include "lexy_engine.h"
#include "menu_bridge.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;
#define CHECK(cond, ...) do { if (!(cond)) { printf("FAIL: " __VA_ARGS__); printf("\n"); failures++; } } while (0)

static double run_clocked(double seconds)
{
    int16_t a[LEXY_BLOCK * 2], b[LEXY_BLOCK * 2];
    const uint8_t clock = 0xF8;
    const double samplesPerClock = LEXY_ENGINE_RATE * 60.0 / (120.0 * 24.0);
    double next = 0, peak = 0;
    long sample = 0;
    for (int blk = 0; blk < (int)(seconds * LEXY_ENGINE_RATE / LEXY_BLOCK); blk++) {
        while (next < sample + LEXY_BLOCK) { lexy_engine_midi(&clock, 1); next += samplesPerClock; }
        lexy_engine_render(a, b);
        for (int i = 0; i < LEXY_BLOCK * 2; i++) if (abs(a[i]) > peak) peak = abs(a[i]);
        sample += LEXY_BLOCK;
    }
    return peak;
}

int main(void)
{
    lexy_engine_init(NULL);
    lexy_engine_set_sync(2);
    lexy_engine_set_outputs(1, 0);

    /* An empty pattern is silent; four kick steps are not. */
    const uint8_t start = 0xFA, stop = 0xFC;
    lexy_engine_midi(&start, 1);
    CHECK(run_clocked(1.0) == 0, "empty pattern made sound");
    lexy_engine_midi(&stop, 1);

    for (int s = 0; s < 16; s += 4) lexy_engine_toggle_step(0, 0, (uint8_t)s);
    LexyStatus st;
    lexy_engine_status(&st);
    CHECK(st.steps[0][0] == 0x1111, "steps bitmask is %04x", st.steps[0][0]);
    lexy_engine_midi(&start, 1);
    double peak = run_clocked(2.0);
    CHECK(peak > 1000, "kick steps peak %.0f", peak);
    lexy_engine_status(&st);
    CHECK(st.running && st.step[0] >= 0, "running %d step %d", st.running, st.step[0]);
    lexy_engine_midi(&stop, 1);

    /* Without a host clock the sequencer runs on its own tempo. */
    lexy_engine_play(1);
    int16_t a[LEXY_BLOCK * 2], b[LEXY_BLOCK * 2];
    peak = 0;
    for (int blk = 0; blk < (int)(2.0 * LEXY_ENGINE_RATE / LEXY_BLOCK); blk++) {
        lexy_engine_render(a, b);
        for (int i = 0; i < LEXY_BLOCK * 2; i++) if (abs(a[i]) > peak) peak = abs(a[i]);
    }
    lexy_engine_status(&st);
    CHECK(st.running && peak > 1000, "internal clock: running %d peak %.0f", st.running, peak);
    lexy_engine_play(0);
    lexy_engine_status(&st);
    CHECK(!st.running, "still running after play(0)");
    lexy_engine_set_sync(2);

    /* Volume of voice 1 is on its mix page (sub page 7, slot 0). */
    uint16_t param; uint8_t text;
    CHECK(lexy_menu_slot(0, 7, 0, &param, &text), "no volume slot");
    char s1[4], cat[17], name[17], value[48];
    lexy_menu_label(text, s1, cat, name);
    const uint8_t before = lexy_engine_param(param);
    lexy_menu_nudge(0, 7, 0, -10);
    const uint8_t after = lexy_engine_param(param);
    lexy_menu_format(param, after, value);
    printf("%s / %s %s: %u -> %u (%s)\n", s1, cat, name, before, after, value);
    CHECK(after == before - 10, "nudge -10 gave %u -> %u", before, after);
    uint8_t lo, hi;
    lexy_menu_range(param, &lo, &hi);
    CHECK(lo == 0 && hi == 127, "volume range %u..%u", lo, hi);
    lexy_menu_nudge(0, 7, 0, 1000);
    CHECK(lexy_engine_param(param) == 127, "nudge clamps to 127, got %u", lexy_engine_param(param));

    /* Saved state brings back steps and parameters. */
    uint8_t *saved = malloc(lexy_engine_state_size());
    lexy_engine_save_state(saved);
    lexy_engine_toggle_step(0, 0, 0);
    lexy_menu_nudge(0, 7, 0, -50);
    CHECK(lexy_engine_load_state(saved, lexy_engine_state_size()), "load rejected");
    lexy_engine_status(&st);
    CHECK(st.steps[0][0] == 0x1111, "restored steps %04x", st.steps[0][0]);
    CHECK(lexy_engine_param(param) == 127, "restored volume %u", lexy_engine_param(param));
    saved[0] = 'X';
    CHECK(!lexy_engine_load_state(saved, lexy_engine_state_size()), "bad magic accepted");
    free(saved);

    printf(failures ? "%d failures\n" : "ok\n", failures);
    return failures != 0;
}
