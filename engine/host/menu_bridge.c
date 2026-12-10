/* Compiles the firmware's menu.c (it is not compiled on its own) and exposes a few of its
   static helpers, so the plugin edits parameters and formats values exactly like the
   hardware's menu does, without changing the firmware file. */
#include "../firmware/Src/menu/menu.c"

#include "menu_bridge.h"

int lexy_menu_slot(uint8_t page, uint8_t sub, uint8_t slot, uint16_t *param, uint8_t *text)
{
    if (page >= NUM_PAGES || sub >= NUM_SUB_PAGES || slot >= 8) return 0;
    const Page *p = &menuPages[page][sub];
    *text = (&p->top1)[slot];
    *param = (&p->bot1)[slot];
    return *param != PAR_NONE && *text != TEXT_EMPTY && *text != TEXT_SKIP;
}

void lexy_menu_label(uint8_t text, char shortName[4], char category[17], char longName[17])
{
    snprintf(shortName, 4, "%.3s", shortNames[valueNames[text].shortName]);
    snprintf(category, 17, "%s", catNames[valueNames[text].category]);
    snprintf(longName, 17, "%s", longNames[valueNames[text].longName]);
}

uint16_t lexy_menu_dtype(uint16_t param) { return (uint16_t)parameter_dtypes[param]; }

/* The values the menu lets a parameter take (menu_encoderChangeParameter's clamps). */
void lexy_menu_range(uint16_t param, uint8_t *min, uint8_t *max)
{
    *min = 0;
    switch (parameter_dtypes[param] & 0xFF) {
    case DTYPE_MENU: *max = (uint8_t)(getMaxEntriesForMenu((uint8_t)(parameter_dtypes[param] >> 8)) - 1); break;
    case DTYPE_ON_OFF:
    case DTYPE_0b1: *max = 1; break;
    case DTYPE_1B16: *min = 1; *max = 16; break;
    case DTYPE_1B64: *min = 1; *max = 64; break;
    case DTYPE_0B15: *max = 15; break;
    case DTYPE_0B100: *max = 100; break;
    case DTYPE_0B255: *max = 255; break;
    case DTYPE_VOICE_LFO: *min = 1; *max = 6; break;
    case DTYPE_TARGET_SELECTION_LFO:
    case DTYPE_TARGET_SELECTION_VELO:
    case DTYPE_AUTOM_TARGET: *max = (uint8_t)(getNumModTargets() - 1); break;
    default: *max = 127; break;
    }
}

/* The value text the hardware shows for a parameter, following menu_repaint(). */
void lexy_menu_format(uint16_t param, uint8_t value, char out[48])
{
    char buf[48];
    memset(buf, 0, sizeof buf);
    switch (parameter_dtypes[param] & 0xFF) {
    case DTYPE_TARGET_SELECTION_VELO:
    case DTYPE_TARGET_SELECTION_LFO:
    case DTYPE_AUTOM_TARGET:
        /* The LCD shows a 3-letter name here and the full one in edit mode; show the full one. */
        if (modTargets[value].param == PAR_NONE) {
            snprintf(buf, sizeof buf, "off");
        } else {
            const Name *n = &valueNames[modTargets[value].nameIdx];
            snprintf(buf, sizeof buf, "%d %s %s", voiceFromModTargValue(value),
                     catNames[n->category], longNames[n->longName]);
        }
        break;
    case DTYPE_ON_OFF:
        snprintf(buf, sizeof buf, "%s", value ? "on" : "off");
        break;
    case DTYPE_MENU:
        getMenuItemNameForValue((uint8_t)(parameter_dtypes[param] >> 8), value, buf);
        break;
    case DTYPE_PM63: {
        const int coarse = param == PAR_COARSE1 || param == PAR_COARSE2 || param == PAR_COARSE3 ||
                           param == PAR_COARSE4 || param == PAR_COARSE5 || param == PAR_COARSE6 ||
                           param == PAR_FM_FREQ1 || param == PAR_FM_FREQ2 || param == PAR_FM_FREQ3 ||
                           param == PAR_MOD_OSC_F1_CYM || param == PAR_MOD_OSC_F2_CYM ||
                           param == PAR_MOD_OSC_F1 || param == PAR_MOD_OSC_F2;
        snprintf(buf, sizeof buf, "%+d", (int)value - (coarse ? 60 : 63));
        break;
    }
    case DTYPE_NOTE_NAME:
        if (param >= PAR_MIDI_NOTE1 && param <= PAR_MIDI_NOTE7 && value == 0)
            snprintf(buf, sizeof buf, "any");
        else
            setNoteName(value, buf);
        break;
    case DTYPE_0b1:
        snprintf(buf, sizeof buf, "%d", value + 1);
        break;
    default:
        if (param == PAR_BPM && value == 0) snprintf(buf, sizeof buf, "EXT");
        else if (param == PAR_BPM && value == 1) snprintf(buf, sizeof buf, "MID");
        else snprintf(buf, sizeof buf, "%d", value);
        break;
    }
    /* The LCD helpers pad with spaces and don't always terminate. */
    buf[sizeof buf - 1] = 0;
    int start = 0, end = (int)strlen(buf);
    while (start < end && buf[start] == ' ') start++;
    while (end > start && buf[end - 1] == ' ') end--;
    snprintf(out, 48, "%.*s", end - start, buf + start);
}

/* menu_parseButton's Load page branch for SAVE_TYPE_KIT (USE_PATTERN_EDIT_BUFFER is 0). */
void lexy_menu_load_kit(uint8_t slot)
{
    if (slot >= NUM_KIT_SLOTS) return;
    menu_selectedPresetNr[SAVE_TYPE_KIT] = slot;
    preset_loadDrumsetRam(slot, 0, 0);
    menu_TargetVoiceGapIndex = getModTargetGapIndex(activeParameters[PAR_TARGET_LFO1 + menu_activeVoice]);
    menu_loadedPresetNr[CURRENT_KIT] = slot;
    preset_touchTimer(PRESET_KIT_TIMER);
    seq_patternSet.kitNr[seq_activePattern] = slot;
}

/* Turns the encoder on one menu slot, as menu_parseEncoder() does in edit mode. */
void lexy_menu_nudge(uint8_t page, uint8_t sub, uint8_t slot, int inc)
{
    const uint8_t savedPage = menu_activePage, savedIndex = menuIndex;
    menu_activePage = page;
    menuIndex = (uint8_t)((sub << PAGE_SHIFT) | (slot & MASK_PARAMETER));
    while (inc != 0) {
        const int8_t step = (int8_t)(inc > 100 ? 100 : (inc < -100 ? -100 : inc));
        menu_encoderChangeParameter(step);
        inc -= step;
    }
    menu_activePage = savedPage;
    menuIndex = savedIndex;
}
