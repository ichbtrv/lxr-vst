#include "lexy_engine.h"

#include "main.h"
#include "Soundengine/Soundengine.h"
#include "Soundengine/Sequencer/sequencer.h"
#include "Soundengine/MIDI/MidiParser.h"
#include "Preset/PresetManager.h"
#include "menu/menu.h"
#include "menu/copyClearTools.h"
#include "Soundengine/MIDI/ParameterArray.h"
#include "ff.h"
#include "Soundengine/MIDI/CortexParser.h"
#include "Soundengine/MIDI/MidiVoiceControl.h"
#include "frontPanelParser_ui.h"

int8_t lexy_seq_step(uint8_t track);

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

/* TIM14 on the hardware: 108 MHz / ((13500 + 1) * 2) gives a 0.25 ms tick. seq_deltaT is
   measured in these ticks. */
#define TICK_RATE 4000.0

extern volatile uint32_t systick_ticks;
void mixer_calcNextSampleBlock(int16_t *output, int16_t *output2);

static double tick_acc;

/* Some parameter slots have no target (ptr NULL). The firmware still reads them, which is
   harmless on the STM32 because address 0 is mapped memory. Point them at a dummy instead. */
static float unmapped_parameter;
static void map_null_parameters(void)
{
    for (int i = 0; i < END_OF_SOUND_PARAMETERS; i++)
        if (!parameterArray[i].ptr)
            parameterArray[i].ptr = &unmapped_parameter;
}

/* The firmware sends a loaded kit to the voices one parameter per audio block, which takes about
   0.36 s. Finish that here, so the first notes after booting or opening a session sound right. */
static void settle_parameters(void)
{
    for (int i = 0; i < END_OF_SOUND_PARAMETERS; i++)
        preset_morph_tick();
}

static void load_globals(void)
{
    if (!preset_loadGlobals())
        preset_createGlobals();
}

/* Loads the project in the current folder. */
static void boot_from_project_folder(void)
{
    load_globals();
    for (uint8_t i = 0; i < NUM_KIT_SLOTS; i++)
        preset_loadDrumsetSD(i, 0);
    morphParameters = mainParameters[0];
    preset_loadDrumsetRam(0, 0, 1);
    for (uint8_t i = 0; i < NUM_KIT_SLOTS; i++)
        preset_loadPatternSD(i);
    seq_copyPatternToBackupBuffer(0);
    for (uint8_t i = 0; i < NUM_KIT_SLOTS; i++)
        preset_loadSongSD(i);
    if (activeParameters[PAR_PATTERN_MODE] == 1) {
        preset_loadDrumsetRam(seq_patternSet.kitNr[seq_activePattern], 0, 1);
        menu_selectedPresetNr[SAVE_TYPE_KIT] = seq_patternSet.kitNr[seq_activePattern];
        menu_loadedPresetNr[CURRENT_KIT] = seq_patternSet.kitNr[seq_activePattern];
    }
}

/* Mirrors the sd_card_ok branch of main(): the last used project, then the edits autosaved in
   the card's tmp folder. */
static void boot_from_card(void)
{
    f_chdir("/proj00");
    load_globals();
    morphParameters = mainParameters[0];
    for (uint8_t i = 0; i < NUM_KIT_SLOTS; i++)
        preset_loadProjectNames(i);

    uint8_t project;
    preset_loadLastUsedProjectNrFromSD(&project);
    /* The firmware indexes its name table with this number unchecked. */
    if (project >= NUM_KIT_SLOTS) project = 0;
    if (preset_loadProject(project, 0) == FR_OK) {
        menu_loadedPresetNr[CURRENT_PROJECT] = menu_selectedPresetNr[SAVE_TYPE_PROJECT] = project;
    } else {
        /* The hardware stays empty when a project has no prj.nfo. Play proj00 instead. */
        f_chdir("/proj00");
        boot_from_project_folder();
    }

    preset_initTmpFolder();
    loadTmpFolderFiles();
    preset_LoadTmpKit();
    preset_LoadTmpPat();
    preset_resetAllSaveTimers();
}

/* A whole card has project folders; the hardware opens the last used one at power-on. A single
   project folder (as packs ship them) holds what one of those would. */
enum { NOT_A_CARD, WHOLE_CARD, PROJECT_FOLDER };
static int card_kind(const char *root)
{
    if (!root || !root[0]) return NOT_A_CARD;
    if (lexy_fs_has(root, "proj00")) return WHOLE_CARD;
    if (lexy_fs_has(root, "glo.cfg") || lexy_fs_has(root, "prj.nfo")) return PROJECT_FOLDER;
    return NOT_A_CARD;
}

int lexy_engine_is_card(const char *folder) { return card_kind(folder) != NOT_A_CARD; }

int lexy_engine_init(const char *card_root)
{
    systick_ticks = 0;
    tick_acc = 0;
    lexy_engine_set_outputs(1, 1);

    menu_init();
    soundengine_init();
    map_null_parameters();
    const int kind = card_kind(card_root);
    if (kind != NOT_A_CARD) {
        lexy_fs_set_root(card_root);
        if (kind == WHOLE_CARD) boot_from_card();
        else boot_from_project_folder();
        settle_parameters();
        return 1;
    }
    copyClear_clearCurrentPattern();
    preset_init(0);
    preset_loadDefaultGlobals();
    /* Without a card the firmware leaves this NULL and morphing reads address 0, which is
       mapped memory on the STM32 but not here. */
    morphParameters = mainParameters[0];
    settle_parameters();
    return 0;
}

void lexy_engine_midi(const uint8_t *bytes, int count)
{
    for (int i = 0; i < count; i++)
        midiParser_parseUartData(bytes[i]);
}

void lexy_engine_set_outputs(int main_connected, int aux_connected)
{
    /* The jack switches mixer.c reads. A set bit means a cable is in. The pins are the ones in
       the firmware's main.h; the comment in mixer.c lists older ones. */
    switch_l1_GPIO_Port->IDR = switch_r1_GPIO_Port->IDR = main_connected ? (switch_l1_Pin | switch_r1_Pin) : 0;
    switch_l2_GPIO_Port->IDR = switch_r2_GPIO_Port->IDR = aux_connected ? (switch_l2_Pin | switch_r2_Pin) : 0;
}

void lexy_engine_set_sync(uint8_t mode) { seq_setExtSync(mode); }
void lexy_engine_set_bpm(uint16_t bpm) { seq_setBpm(bpm); }

void lexy_engine_render(int16_t main_out[LEXY_BLOCK * 2], int16_t aux_out[LEXY_BLOCK * 2])
{
    /* On the hardware, seq_tick() runs far faster than the 4 kHz tick, so every tick is seen.
       Step the clock one tick at a time across this block, then render it. */
    tick_acc += LEXY_BLOCK * TICK_RATE / LEXY_ENGINE_RATE;
    while (tick_acc >= 1.0) {
        tick_acc -= 1.0;
        systick_ticks++;
        seq_tick();
    }
    memset(main_out, 0, sizeof(int16_t) * LEXY_BLOCK * 2);
    memset(aux_out, 0, sizeof(int16_t) * LEXY_BLOCK * 2);
    /* The mixer's second buffer is DAC 1 ("St1" in the menu), the first is DAC 2 ("St2"). */
    mixer_calcNextSampleBlock(aux_out, main_out);
    preset_morph_tick();
}

void lexy_engine_select_track(uint8_t track)
{
    if (track >= NUM_TRACKS) return;
    menu_setActiveVoice(track);
    frontParser_activeTrack = track;
}

void lexy_engine_trigger(uint8_t track, uint8_t velocity)
{
    if (track < NUM_TRACKS) voiceControl_noteOn(track, SEQ_DEFAULT_NOTE, velocity, 0);
}

void lexy_engine_toggle_step(uint8_t pattern, uint8_t track, uint8_t step)
{
    if (pattern < NUM_PATTERN && track < NUM_TRACKS && step < NUM_STEPS)
        seq_toggleMainStep(track, step, pattern);
}

void lexy_engine_set_mute(uint8_t track, uint8_t muted)
{
    if (track < NUM_TRACKS) seq_setMute(track, muted);
}

void lexy_engine_select_pattern(uint8_t pattern)
{
    if (pattern < NUM_PATTERN) seq_setNextPattern(pattern);
}

void lexy_engine_play(uint8_t run)
{
    if (run) seq_setExtSync(0);
    seq_setRunning(run);
}

void lexy_engine_select_step(uint8_t pattern, uint8_t track, uint8_t step)
{
    if (pattern >= NUM_PATTERN || track >= NUM_TRACKS || step >= NUM_STEPS) return;
    lexy_engine_select_track(track);
    frontPanel_sendData(SEQ_CC, SEQ_SET_SHOWN_PATTERN, pattern);
    activeParameters[PAR_ACTIVE_STEP] = step;
    frontPanel_sendData(SEQ_CC, SEQ_SELECT_ACTIVE_STEP, step);
    frontPanel_sendData(SEQ_CC, SEQ_REQUEST_STEP_PARAMS, step);
}

void lexy_engine_roll(uint8_t track, uint8_t on)
{
    if (track < NUM_TRACKS) frontPanel_sendData(SEQ_CC, SEQ_ROLL_ON_OFF, (uint8_t)((on ? 0x10 : 0) | track));
}

/* The firmware loads kits and patterns by slot number (NN-*.snd, NN-*.pat) from the card's
   current folder. Importing copies the file into an empty folder under the slot's name, points
   the card there for one load, then back. */
static int load_staged(const char *path, uint8_t slot, const char *ext, int (*load)(uint8_t))
{
    const char *tmp = getenv("TMPDIR");
    char dir[1024], staged[1100];
    snprintf(dir, sizeof dir, "%s/lexy-import-XXXXXX", tmp && tmp[0] ? tmp : "/tmp");
    if (!mkdtemp(dir)) return 0;
    snprintf(staged, sizeof staged, "%s/%02u-IMPORT.%s", dir, slot, ext);

    int ok = 0;
    FILE *in = fopen(path, "rb"), *out = in ? fopen(staged, "wb") : NULL;
    if (in && out) {
        char buf[4096];
        size_t n;
        ok = 1;
        while ((n = fread(buf, 1, sizeof buf, in)) > 0)
            if (fwrite(buf, 1, n, out) != n) ok = 0;
    }
    if (in) fclose(in);
    if (out) fclose(out);
    if (ok) {
        lexy_fs_push_root(dir);
        ok = load(slot);
        lexy_fs_pop_root();
    }
    remove(staged);
    rmdir(dir);
    return ok;
}

static int load_kit(uint8_t slot) { return preset_loadDrumsetSD(slot, 0) == FR_OK; }
static int load_pattern(uint8_t slot) { return preset_loadPatternSD(slot) == FR_OK; }

int lexy_engine_import_kit(const char *path)
{
    const uint8_t slot = menu_loadedPresetNr[CURRENT_KIT] % NUM_KIT_SLOTS;
    uint8_t params[END_OF_SOUND_PARAMETERS];
    char name[8];
    memcpy(params, mainParameters[slot], sizeof params);
    memcpy(name, savefileNames[slot][KIT_NAMES], sizeof name);
    if (!load_staged(path, slot, "snd", load_kit)) {
        memcpy(mainParameters[slot], params, sizeof params);
        memcpy(savefileNames[slot][KIT_NAMES], name, sizeof name);
        return 0;
    }
    preset_loadDrumsetRam(slot, 0, 1);
    return 1;
}

int lexy_engine_import_pattern(const char *path)
{
    static Step steps[NUM_TRACKS][NUM_STEPS];
    static StepTiming timing[NUM_TRACKS][NUM_STEPS];
    uint16_t bars[NUM_BARS][NUM_TRACKS];
    uint8_t length[NUM_TRACKS];
    char name[8];
    const uint8_t p = seq_activePattern;
    memcpy(steps, seq_patternSet.seq_subStepPattern[p], sizeof steps);
    memcpy(timing, seq_patternSet.seq_stepTiming[p], sizeof timing);
    for (int b = 0; b < NUM_BARS; b++) memcpy(bars[b], seq_patternSet.seq_mainSteps[b][p], sizeof bars[b]);
    memcpy(length, seq_patternSet.length[p], sizeof length);
    const uint8_t shuffle = seq_patternSet.shuffle[p], kitNr = seq_patternSet.kitNr[p];
    memcpy(name, savefileNames[p][PATTERN_NAMES], sizeof name);

    if (!load_staged(path, p, "pat", load_pattern)) {
        memcpy(seq_patternSet.seq_subStepPattern[p], steps, sizeof steps);
        memcpy(seq_patternSet.seq_stepTiming[p], timing, sizeof timing);
        for (int b = 0; b < NUM_BARS; b++) memcpy(seq_patternSet.seq_mainSteps[b][p], bars[b], sizeof bars[b]);
        memcpy(seq_patternSet.length[p], length, sizeof length);
        seq_patternSet.shuffle[p] = shuffle;
        seq_patternSet.kitNr[p] = kitNr;
        memcpy(savefileNames[p][PATTERN_NAMES], name, sizeof name);
        return 0;
    }
    /* Keep it when the pattern changes, as loading a project does. */
    seq_copyPatternToBackupBuffer(p);
    return 1;
}

/* NUM_PATTERN is an unparenthesised 16*4. */
void lexy_engine_steps(uint8_t pattern, uint16_t out[LEXY_TRACKS][LEXY_STEPS / 16])
{
    for (int t = 0; t < NUM_TRACKS; t++)
        for (int b = 0; b < NUM_BARS; b++)
            out[t][b] = seq_patternSet.seq_mainSteps[b][pattern % (NUM_PATTERN)][t];
}

void lexy_engine_status(LexyStatus *out)
{
    out->running = seq_isRunning();
    out->activePattern = seq_activePattern;
    out->pendingPattern = seq_pendingPattern;
    out->bpm = seq_getBpm();
    for (uint8_t t = 0; t < NUM_TRACKS; t++) {
        out->step[t] = lexy_seq_step(t);
        out->muted[t] = seq_isTrackMuted(t);
        out->length[t] = seq_getTrackLength(t);
        for (uint8_t s = 0; s < NUM_STEPS; s++) {
            out->velocity[t][s] = seq_patternSet.seq_subStepPattern[seq_activePattern][t][s].volume & STEP_VOLUME_MASK;
            out->flam[t][s] = seq_patternSet.seq_stepTiming[seq_activePattern][t][s].flam;
        }
    }
    lexy_engine_steps(seq_activePattern, out->steps);
    out->kit = menu_loadedPresetNr[CURRENT_KIT];
    for (int k = 0; k < LEXY_KITS; k++) {
        memcpy(out->kitNames[k], savefileNames[k][KIT_NAMES], 8);
        out->kitNames[k][8] = 0;
    }
}

uint16_t lexy_engine_num_params(void) { return NUM_PARAMS; }
uint8_t lexy_engine_param(uint16_t param) { return param < NUM_PARAMS ? activeParameters[param] : 0; }

typedef struct {
    char magic[4];
    uint32_t numParams;
    uint32_t patternSetSize;
} StateHeader;

size_t lexy_engine_state_size(void)
{
    return sizeof(StateHeader) + NUM_PARAMS + sizeof(PatternSet);
}

void lexy_engine_save_state(uint8_t *out)
{
    const StateHeader h = { {'L', 'X', 'Y', '1'}, NUM_PARAMS, (uint32_t)sizeof(PatternSet) };
    memcpy(out, &h, sizeof h);
    memcpy(out + sizeof h, activeParameters, NUM_PARAMS);
    memcpy(out + sizeof h + NUM_PARAMS, &seq_patternSet, sizeof(PatternSet));
}

int lexy_engine_load_state(const uint8_t *data, size_t size)
{
    StateHeader h;
    if (size != lexy_engine_state_size()) return 0;
    memcpy(&h, data, sizeof h);
    if (memcmp(h.magic, "LXY1", 4) != 0 || h.numParams != NUM_PARAMS || h.patternSetSize != sizeof(PatternSet))
        return 0;
    memcpy(activeParameters, data + sizeof h, NUM_PARAMS);
    memcpy(&seq_patternSet, data + sizeof h + NUM_PARAMS, sizeof(PatternSet));
    /* The state doesn't say which pattern was active, and the card may have booted into any.
       Open on the first one, and keep it when the pattern changes. */
    menu_playedPattern = menu_shownPattern = seq_activePattern = seq_pendingPattern = 0;
    menu_selectedPresetNr[SAVE_TYPE_PATTERN] = 0;
    frontPanel_sendData(SEQ_CC, SEQ_SET_SHOWN_PATTERN, 0);
    seq_copyPatternToBackupBuffer(0);
    /* The same calls the firmware makes after loading a kit and the globals from the card. */
    preset_sendDrumsetParameters();
    menu_sendAllGlobals();
    settle_parameters();
    return 1;
}
