/* The editing API the plugin UI uses: steps play when the sequencer runs, the menu edits
   parameters with the hardware's rules, and saved state restores patterns. */
#include "lexy_engine.h"
#include "menu_bridge.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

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

    /* The step page (page 11) edits the selected step's velocity and flam, and selecting a
       step shows that step's own values, as the hardware's sequencer replies to the menu. */
    uint16_t velParam, flamParam;
    CHECK(lexy_menu_slot(11, 0, 0, &velParam, &text), "no step velocity slot");
    CHECK(lexy_menu_slot(11, 0, 4, &flamParam, &text), "no step flam slot");
    lexy_engine_select_step(0, 0, 4);
    const uint8_t stepVel = lexy_engine_param(velParam);
    lexy_menu_nudge(11, 0, 0, -27);
    lexy_menu_nudge(11, 0, 4, 3);
    lexy_engine_status(&st);
    CHECK(st.velocity[0][4] == stepVel - 27, "step velocity %u, wanted %u", st.velocity[0][4], stepVel - 27);
    CHECK(st.flam[0][4] == 3, "step flam %u, wanted 3 (x4)", st.flam[0][4]);
    lexy_engine_select_step(0, 0, 8);
    CHECK(lexy_engine_param(velParam) == st.velocity[0][8], "step 8 shows velocity %u, has %u", lexy_engine_param(velParam), st.velocity[0][8]);
    CHECK(lexy_engine_param(flamParam) == 0, "step 8 shows flam %u", lexy_engine_param(flamParam));
    lexy_engine_select_step(0, 0, 4);
    CHECK(lexy_engine_param(velParam) == stepVel - 27, "step 4 shows velocity %u", lexy_engine_param(velParam));
    CHECK(lexy_engine_param(flamParam) == 3, "step 4 shows flam %u", lexy_engine_param(flamParam));

    /* Holding roll plays a track with no steps; releasing it stops. */
    lexy_engine_set_mute(0, 1);
    lexy_engine_midi(&start, 1);
    CHECK(run_clocked(0.5) == 0, "track 1 is not silent before roll");
    lexy_engine_roll(1, 1);
    peak = run_clocked(1.0);
    CHECK(peak > 1000, "roll peak %.0f", peak);
    lexy_engine_roll(1, 0);
    run_clocked(1.0);
    CHECK(run_clocked(0.5) == 0, "track 1 still plays after releasing roll");
    lexy_engine_midi(&stop, 1);
    lexy_engine_set_mute(0, 0);

    /* A kit file as the hardware saves it (8-byte name, then the sound parameters by PAR_
       number) imports into the current kit; a pattern file (PatV03) into the active pattern. */
    char dir[] = "/tmp/lexy-test-XXXXXX";
    CHECK(mkdtemp(dir) != NULL, "no temp dir");
    char kitPath[64], patPath[64], badPath[64];
    snprintf(kitPath, sizeof kitPath, "%s/07-BOOM.snd", dir);
    snprintf(patPath, sizeof patPath, "%s/12-GROOVE.pat", dir);
    snprintf(badPath, sizeof badPath, "%s/junk.pat", dir);

    uint8_t kit[8 + 228];
    memcpy(kit, "BOOM    ", 8);
    for (int i = 0; i < 228; i++) kit[8 + i] = lexy_engine_param((uint16_t)i);
    kit[8 + param] = 42;
    FILE *f = fopen(kitPath, "wb");
    fwrite(kit, 1, sizeof kit, f);
    fclose(f);
    CHECK(lexy_engine_import_kit(kitPath), "kit import failed");
    CHECK(lexy_engine_param(param) == 42, "imported kit volume %u, wanted 42", lexy_engine_param(param));

    f = fopen(patPath, "wb");
    fwrite("GROOVE  PatV03", 1, 14, f);
    for (int t = 0; t < LEXY_TRACKS; t++) {
        uint8_t stepData[LEXY_STEPS * 7] = {0}, timing[LEXY_STEPS] = {0};
        for (int s = 0; s < LEXY_STEPS; s++) { stepData[s * 7] = 0x80 | 100; stepData[s * 7 + 1] = 127; stepData[s * 7 + 2] = 60; }
        timing[2] = t == 2 ? 3 : 0;
        fwrite(stepData, 1, sizeof stepData, f);
        fwrite(timing, 1, sizeof timing, f);
    }
    for (int t = 0; t < LEXY_TRACKS; t++)
        for (int b = 0; b < 4; b++) { const uint16_t bits = b ? 0 : t == 0 ? 0x1111 : t == 2 ? 0x0F0F : 0; fwrite(&bits, 2, 1, f); }
    const uint8_t tail[1 + LEXY_TRACKS + 1] = {0, 16, 16, 16, 16, 16, 16, 16, 0};
    fwrite(tail, 1, sizeof tail, f);
    fclose(f);
    CHECK(lexy_engine_import_pattern(patPath), "pattern import failed");
    lexy_engine_status(&st);
    CHECK(st.steps[2][0] == 0x0F0F, "imported pattern track 3 bits %04x", st.steps[2][0]);
    CHECK(st.flam[2][2] == 3, "imported pattern flam %u", st.flam[2][2]);

    /* A file that isn't a pattern leaves the active pattern as it was. */
    f = fopen(badPath, "wb");
    fwrite("nope", 1, 4, f);
    fclose(f);
    CHECK(!lexy_engine_import_pattern(badPath), "junk pattern accepted");
    lexy_engine_status(&st);
    CHECK(st.steps[2][0] == 0x0F0F, "junk import changed the pattern: %04x", st.steps[2][0]);
    CHECK(!lexy_engine_import_kit("/nonexistent/00-x.snd"), "missing kit accepted");
    CHECK(lexy_engine_param(param) == 42, "failed kit import changed volume to %u", lexy_engine_param(param));

    /* The import survives a pattern change and coming back, unlike unsaved edits. */
    lexy_engine_select_pattern(1);
    lexy_engine_midi(&start, 1);
    run_clocked(2.5);
    lexy_engine_select_pattern(0);
    run_clocked(2.5);
    lexy_engine_midi(&stop, 1);
    lexy_engine_status(&st);
    CHECK(st.activePattern == 0 && st.steps[2][0] == 0x0F0F, "after switching back: pattern %u bits %04x", st.activePattern, st.steps[2][0]);
    unlink(kitPath); unlink(patPath); unlink(badPath); rmdir(dir);

    /* The status shows the active pattern's own steps, whichever pattern that is. */
    for (uint8_t p = 1; p < 64; p += 9) {
        lexy_engine_select_pattern(p);
        lexy_engine_toggle_step(p, 3, p % 16);
        lexy_engine_status(&st);
        CHECK(st.activePattern == p && st.steps[3][0] == 1u << (p % 16), "pattern %u shows bits %04x", st.activePattern, st.steps[3][0]);
    }
    lexy_engine_select_pattern(0);

    /* Saved state brings back steps and parameters. */
    uint8_t *saved = malloc(lexy_engine_state_size());
    const uint8_t savedVolume = lexy_engine_param(param);
    lexy_engine_save_state(saved);
    lexy_engine_toggle_step(0, 0, 0);
    lexy_menu_nudge(0, 7, 0, -50);
    CHECK(lexy_engine_load_state(saved, lexy_engine_state_size()), "load rejected");
    lexy_engine_status(&st);
    CHECK(st.steps[0][0] == 0x1111, "restored steps %04x", st.steps[0][0]);
    CHECK(lexy_engine_param(param) == savedVolume, "restored volume %u, wanted %u", lexy_engine_param(param), savedVolume);
    saved[0] = 'X';
    CHECK(!lexy_engine_load_state(saved, lexy_engine_state_size()), "bad magic accepted");
    free(saved);

    printf(failures ? "%d failures\n" : "ok\n", failures);
    return failures != 0;
}
