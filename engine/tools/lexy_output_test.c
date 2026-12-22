/* The AudioOut setting sends a voice to the output jacks the hardware sends it to, and to the
   ones that are plugged in when St2 is not. */
#include "lexy_engine.h"
#include "menu_bridge.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;
#define CHECK(cond, ...) do { if (!(cond)) { printf("FAIL: " __VA_ARGS__); printf("\n"); failures++; } } while (0)

enum { ST1_L = 1, ST1_R = 2, ST2_L = 4, ST2_R = 8 };

/* Plays voice 1 and returns which of the four jacks carried sound. */
static int jacks(void)
{
    int16_t st1[LEXY_BLOCK * 2], st2[LEXY_BLOCK * 2];
    int heard = 0;
    lexy_engine_trigger(0, 110);
    for (int b = 0; b < 300; b++) {
        lexy_engine_render(st1, st2);
        for (int i = 0; i < LEXY_BLOCK; i++) {
            if (abs(st1[i * 2]) > 100) heard |= ST1_L;
            if (abs(st1[i * 2 + 1]) > 100) heard |= ST1_R;
            if (abs(st2[i * 2]) > 100) heard |= ST2_L;
            if (abs(st2[i * 2 + 1]) > 100) heard |= ST2_R;
        }
    }
    return heard;
}

static int find_slot(const char *label, uint8_t *page, uint8_t *sub, uint8_t *slot, uint16_t *param)
{
    char s[4], cat[17], name[17];
    uint8_t text;
    for (*page = 0; *page < 12; (*page)++)
        for (*sub = 0; *sub < 8; (*sub)++)
            for (*slot = 0; *slot < 8; (*slot)++) {
                if (!lexy_menu_slot(*page, *sub, *slot, param, &text)) continue;
                lexy_menu_label(text, s, cat, name);
                if (strncmp(name, label, strlen(label)) == 0) return 1;
            }
    return 0;
}

int main(void)
{
    static const struct { const char *out; int both, st1Only; } routes[] = {
        {"St1", ST1_L | ST1_R, ST1_L | ST1_R},
        {"St2", ST2_L | ST2_R, ST1_L | ST1_R},
        {"L1", ST1_L, ST1_L},
        {"R1", ST1_R, ST1_R},
        {"L2", ST2_L, ST1_L},
        {"R2", ST2_R, ST1_R},
    };
    uint8_t page, sub, slot, panPage, panSub, panSlot;
    uint16_t out, pan;
    lexy_engine_init(NULL);
    CHECK(find_slot("AudioOut", &page, &sub, &slot, &out), "no AudioOut slot");
    CHECK(find_slot("Pan", &panPage, &panSub, &panSlot, &pan), "no Pan slot");
    if (failures) return 1;
    lexy_menu_nudge(panPage, panSub, panSlot, 63 - lexy_engine_param(pan));

    for (size_t r = 0; r < sizeof routes / sizeof routes[0]; r++) {
        char value[48];
        lexy_menu_nudge(page, sub, slot, (int)r - lexy_engine_param(out));
        lexy_menu_format(out, lexy_engine_param(out), value);
        CHECK(strcmp(value, routes[r].out) == 0, "output %zu is called '%s', wanted %s", r, value, routes[r].out);
        lexy_engine_set_outputs(1, 1);
        int heard = jacks();
        CHECK(heard == routes[r].both, "%s, both outputs on: heard on %x, wanted %x", value, heard, routes[r].both);
        lexy_engine_set_outputs(1, 0);
        heard = jacks();
        CHECK(heard == routes[r].st1Only, "%s, St2 off: heard on %x, wanted %x", value, heard, routes[r].st1Only);
    }

    printf(failures ? "%d failures\n" : "ok\n", failures);
    return failures != 0;
}
