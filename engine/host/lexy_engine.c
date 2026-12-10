#include "lexy_engine.h"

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

int8_t lexy_seq_step(uint8_t track);

#include <string.h>
#include <unistd.h>

/* TIM14 on the hardware: 108 MHz / ((13500 + 1) * 2) gives a 0.25 ms tick. seq_deltaT is
   measured in these ticks. */
#define TICK_RATE 4000.0

extern volatile uint32_t systick_ticks;
extern GPIO_TypeDef lexy_gpio[11];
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

static void boot_from_card(void)
{
    /* Mirrors the sd_card_ok branch of main() with LOAD_PROJECT_ON_BOOT off. */
    if (!preset_loadGlobals())
        preset_createGlobals();
    for (uint8_t i = 0; i < NUM_KIT_SLOTS; i++)
        preset_loadDrumsetSD(i, 0);
    morphParameters = mainParameters[0];
    preset_loadDrumsetRam(0, 0, 1);
    for (uint8_t i = 0; i < NUM_KIT_SLOTS; i++)
        preset_loadPatternSD(i);
    seq_copyPatternToBackupBuffer(0);
    for (uint8_t i = 0; i < NUM_KIT_SLOTS; i++)
        preset_loadProjectNames(i);
    f_chdir("/proj00");
    for (uint8_t i = 0; i < NUM_KIT_SLOTS; i++)
        preset_loadSongSD(i);
    if (activeParameters[PAR_PATTERN_MODE] == 1) {
        preset_loadDrumsetRam(seq_patternSet.kitNr[seq_activePattern], 0, 1);
        menu_selectedPresetNr[SAVE_TYPE_KIT] = seq_patternSet.kitNr[seq_activePattern];
        menu_loadedPresetNr[CURRENT_KIT] = seq_patternSet.kitNr[seq_activePattern];
    }
}

static int has_card(const char *root)
{
    char path[1100];
    if (!root || !root[0]) return 0;
    snprintf(path, sizeof path, "%s/glo.cfg", root);
    return access(path, R_OK) == 0;
}

void lexy_engine_init(const char *card_root)
{
    systick_ticks = 0;
    tick_acc = 0;
    lexy_engine_set_outputs(1, 1);

    menu_init();
    soundengine_init();
    map_null_parameters();
    if (has_card(card_root)) {
        lexy_fs_set_root(card_root);
        boot_from_card();
    } else {
        copyClear_clearCurrentPattern();
        preset_init(0);
        preset_loadDefaultGlobals();
        /* Without a card the firmware leaves this NULL and morphing reads address 0, which is
           mapped memory on the STM32 but not here. */
        morphParameters = mainParameters[0];
    }
}

void lexy_engine_midi(const uint8_t *bytes, int count)
{
    for (int i = 0; i < count; i++)
        midiParser_parseUartData(bytes[i]);
}

void lexy_engine_set_outputs(int main_connected, int aux_connected)
{
    /* mixer.c reads the jack switches (switch_*_Pin there): L1/R1 on GPIOD pins 6/7,
       L2/R2 on GPIOB pins 3/4. A set bit means a cable is in. */
    lexy_gpio[3].IDR = main_connected ? (GPIO_PIN_6 | GPIO_PIN_7) : 0;
    lexy_gpio[1].IDR = aux_connected ? (GPIO_PIN_3 | GPIO_PIN_4) : 0;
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

void lexy_engine_steps(uint8_t pattern, uint16_t out[LEXY_TRACKS][LEXY_STEPS / 16])
{
    for (int t = 0; t < NUM_TRACKS; t++)
        for (int b = 0; b < NUM_BARS; b++)
            out[t][b] = seq_patternSet.seq_mainSteps[b][pattern % NUM_PATTERN][t];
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
    }
    lexy_engine_steps(seq_activePattern, out->steps);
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
    /* The same calls the firmware makes after loading a kit and the globals from the card. */
    preset_sendDrumsetParameters();
    menu_sendAllGlobals();
    return 1;
}
