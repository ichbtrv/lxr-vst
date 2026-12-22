/* Booting from the folders people have: a copy of a whole card (it plays the last used
   project and the autosaved edits, like the hardware at power-on) or one project folder as packs ship them, with the FAT-style upper-case
   names a card gets. Anything else is not a card. */
#include "lexy_engine.h"
#include "menu_bridge.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static int failures;
#define CHECK(cond, ...) do { if (!(cond)) { printf("FAIL: " __VA_ARGS__); printf("\n"); failures++; } } while (0)

#define SOUND_PARAMS 228

static void write_file(const char *path, const void *data, size_t size)
{
    FILE *f = fopen(path, "wb");
    fwrite(data, 1, size, f);
    fclose(f);
}

static void write_pattern_data(FILE *f, uint16_t kickBits)
{
    for (int t = 0; t < LEXY_TRACKS; t++) {
        uint8_t steps[LEXY_STEPS * 7] = {0}, timing[LEXY_STEPS] = {0};
        for (int s = 0; s < LEXY_STEPS; s++) { steps[s * 7] = 0x80 | 100; steps[s * 7 + 1] = 127; steps[s * 7 + 2] = 60; }
        fwrite(steps, 1, sizeof steps, f);
        fwrite(timing, 1, sizeof timing, f);
    }
    for (int t = 0; t < LEXY_TRACKS; t++)
        for (int b = 0; b < 4; b++) { const uint16_t bits = t == 0 && b == 0 ? kickBits : 0; fwrite(&bits, 2, 1, f); }
    const uint8_t tail[1 + LEXY_TRACKS + 1] = {0, 16, 16, 16, 16, 16, 16, 16, 0};
    fwrite(tail, 1, sizeof tail, f);
}

/* A project's kit 00 and pattern 00, named as the hardware saves them. */
static void write_project(const char *dir, const uint8_t *kit, uint16_t kickBits)
{
    char path[512];
    snprintf(path, sizeof path, "%s/00-CARDK.SND", dir);
    write_file(path, kit, 8 + SOUND_PARAMS);

    snprintf(path, sizeof path, "%s/00-CARDK.PAT", dir);
    FILE *f = fopen(path, "wb");
    fwrite("CARDK   PatV03", 1, 14, f);
    write_pattern_data(f, kickBits);
    fclose(f);

    snprintf(path, sizeof path, "%s/PRJ.NFO", dir);
    write_file(path, "CARDK   ", 8);
}

/* What the hardware autosaves in the card's tmp folder: the current kit and pattern. */
static void write_autosave(const char *dir, const uint8_t *params, uint8_t kitNr, uint8_t pattern, uint16_t kickBits)
{
    char path[512];
    snprintf(path, sizeof path, "%s/TMP.SND", dir);
    FILE *f = fopen(path, "wb");
    fwrite(&kitNr, 1, 1, f);
    fwrite(params, 1, SOUND_PARAMS, f);
    fclose(f);

    snprintf(path, sizeof path, "%s/TMP.PAT", dir);
    f = fopen(path, "wb");
    fwrite(&pattern, 1, 1, f);
    write_pattern_data(f, kickBits);
    fclose(f);
}

static int peak(int blocks)
{
    int16_t a[LEXY_BLOCK * 2], b[LEXY_BLOCK * 2];
    int p = 0;
    while (blocks-- > 0) {
        lexy_engine_render(a, b);
        for (int i = 0; i < LEXY_BLOCK * 2; i++) if (abs(a[i]) > p) p = abs(a[i]);
    }
    return p;
}

int main(void)
{
    uint16_t volume; uint8_t text;
    CHECK(lexy_menu_slot(0, 7, 0, &volume, &text), "no volume slot");
    CHECK(!lexy_engine_init(NULL), "booted from no folder");
    uint8_t kit[8 + SOUND_PARAMS];
    memcpy(kit, "CARDK   ", 8);
    for (int i = 0; i < SOUND_PARAMS; i++) kit[8 + i] = lexy_engine_param((uint16_t)i);
    kit[8 + volume] = 33;

    char root[] = "/tmp/lexy-card-XXXXXX";
    CHECK(mkdtemp(root) != NULL, "no temp dir");
    char card[256], proj00[256], proj01[256], project[256], pack[256], packInner[256];
    snprintf(card, sizeof card, "%s/card", root);
    snprintf(proj00, sizeof proj00, "%s/PROJ00", card);
    snprintf(proj01, sizeof proj01, "%s/PROJ01", card);
    snprintf(project, sizeof project, "%s/project", root);
    snprintf(pack, sizeof pack, "%s/pack", root);
    snprintf(packInner, sizeof packInner, "%s/pack/ProjectFiles", root);
    mkdir(card, 0755); mkdir(proj00, 0755); mkdir(proj01, 0755);
    mkdir(project, 0755); mkdir(pack, 0755); mkdir(packInner, 0755);
    write_project(proj00, kit, 0x1111);
    char second[300];
    snprintf(second, sizeof second, "%s/01-SECND.SND", proj00);
    memcpy(kit, "SECND   ", 8);
    kit[8 + volume] = 77;
    write_file(second, kit, 8 + SOUND_PARAMS);
    memcpy(kit, "CARDK   ", 8);
    kit[8 + volume] = 99;
    write_project(proj01, kit, 0x0101); /* not the last used project */
    kit[8 + volume] = 55;
    write_project(project, kit, 0x00FF);

    LexyStatus st;
    CHECK(lexy_engine_is_card(card) && lexy_engine_init(card), "whole card not booted");
    lexy_engine_status(&st);
    CHECK(lexy_engine_param(volume) == 33, "whole card: kit volume %u, wanted proj00's 33", lexy_engine_param(volume));
    CHECK(st.steps[0][0] == 0x1111, "whole card: pattern bits %04x, wanted proj00's 1111", st.steps[0][0]);

    /* Every kit of the project is in memory; switching plays another one. */
    CHECK(st.kit == 0 && strcmp(st.kitNames[0], "CARDK   ") == 0, "current kit %u '%s'", st.kit, st.kitNames[0]);
    CHECK(strcmp(st.kitNames[1], "SECND   ") == 0, "kit 1 named '%s'", st.kitNames[1]);
    lexy_menu_load_kit(1);
    lexy_engine_status(&st);
    CHECK(st.kit == 1 && lexy_engine_param(volume) == 77, "after switching: kit %u volume %u", st.kit, lexy_engine_param(volume));
    lexy_menu_load_kit(0);
    lexy_engine_status(&st);
    CHECK(st.kit == 0 && lexy_engine_param(volume) == 33, "switching back: kit %u volume %u", st.kit, lexy_engine_param(volume));

    /* The hardware opens the project in proj.idx, the last one used. */
    char index[300], tmp[300];
    snprintf(index, sizeof index, "%s/PROJ.IDX", card);
    snprintf(tmp, sizeof tmp, "%s/TMP", card);
    write_file(index, "\x01", 1);
    CHECK(lexy_engine_init(card), "card with proj.idx not booted");
    lexy_engine_status(&st);
    CHECK(lexy_engine_param(volume) == 99, "last used project: kit volume %u, wanted proj01's 99", lexy_engine_param(volume));
    CHECK(st.steps[0][0] == 0x0101, "last used project: pattern bits %04x, wanted proj01's 0101", st.steps[0][0]);
    uint8_t *session = malloc(lexy_engine_state_size());
    lexy_engine_save_state(session);

    /* Then it brings back the edits it autosaved, at once: the volume of 0 is heard (as
       silence) from the first hit. */
    kit[8 + volume] = 0;
    write_autosave(tmp, kit + 8, 1, 2, 0x0F0F);
    CHECK(lexy_engine_init(card), "card with autosave not booted");
    lexy_engine_status(&st);
    CHECK(lexy_engine_param(volume) == 0 && st.kit == 1, "autosave: kit %u volume %u", st.kit, lexy_engine_param(volume));
    CHECK(st.activePattern == 2 && st.steps[0][0] == 0x0F0F, "autosave: pattern %u bits %04x", st.activePattern, st.steps[0][0]);
    peak(20);
    lexy_engine_trigger(0, 127);
    int p = peak(100);
    CHECK(p == 0, "autosaved volume 0 peaks at %d", p);
    uint8_t *quiet = malloc(lexy_engine_state_size());
    lexy_engine_save_state(quiet);

    /* A saved session opens on its first pattern whatever the card autosaved, sounds right at
       once, and keeps that pattern when another one is picked. */
    CHECK(lexy_engine_load_state(session, lexy_engine_state_size()), "session rejected");
    lexy_engine_status(&st);
    CHECK(st.activePattern == 0 && st.steps[0][0] == 0x0101, "session: pattern %u bits %04x", st.activePattern, st.steps[0][0]);
    peak(20);
    lexy_engine_trigger(0, 127);
    p = peak(100);
    CHECK(p > 1000, "session volume 99 peaks at %d", p);
    CHECK(lexy_engine_load_state(quiet, lexy_engine_state_size()), "quiet session rejected");
    peak(20);
    lexy_engine_trigger(0, 127);
    p = peak(100);
    CHECK(p == 0, "session volume 0 peaks at %d", p);
    free(quiet);
    CHECK(lexy_engine_load_state(session, lexy_engine_state_size()), "session rejected again");
    lexy_engine_select_pattern(1);
    lexy_engine_select_pattern(0);
    lexy_engine_status(&st);
    CHECK(st.steps[0][0] == 0x0101, "session pattern after switching back: %04x", st.steps[0][0]);
    free(session);

    /* A damaged index falls back to the first project. */
    char autosaved[320];
    snprintf(autosaved, sizeof autosaved, "%s/TMP.SND", tmp); unlink(autosaved);
    snprintf(autosaved, sizeof autosaved, "%s/TMP.PAT", tmp); unlink(autosaved);
    write_file(index, "\xC8", 1);
    CHECK(lexy_engine_init(card), "card with a damaged proj.idx not booted");
    CHECK(lexy_engine_param(volume) == 33, "damaged proj.idx: kit volume %u, wanted proj00's 33", lexy_engine_param(volume));
    kit[8 + volume] = 55;

    CHECK(lexy_engine_is_card(project) && lexy_engine_init(project), "project folder not booted");
    lexy_engine_status(&st);
    CHECK(lexy_engine_param(volume) == 55, "project folder: kit volume %u", lexy_engine_param(volume));
    CHECK(st.steps[0][0] == 0x00FF, "project folder: pattern bits %04x", st.steps[0][0]);

    CHECK(!lexy_engine_is_card(pack), "a folder of project folders counted as a card");
    CHECK(!lexy_engine_init(pack), "booted from a folder that isn't a card");

    char cmd[300];
    snprintf(cmd, sizeof cmd, "rm -rf '%s'", root);
    system(cmd);
    printf(failures ? "%d failures\n" : "ok\n", failures);
    return failures != 0;
}
