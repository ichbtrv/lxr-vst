/* Desktop replacements for the LXR's hardware drivers (LCD, LEDs, buttons, faders,
   UART, USB, trigger jacks, codec). The engine calls these; on desktop they do nothing
   unless noted. */
#include "stm32f7xx_hal.h"
#include "Soundengine/config.h"
#include "Soundengine/MIDI/MidiMessages.h"

DWT_Type lexy_dwt;
FPU_Type lexy_fpu;
GPIO_TypeDef lexy_gpio[11];

I2S_HandleTypeDef hi2s2, hi2s3;
UART_HandleTypeDef huart3;
TIM_HandleTypeDef htim2;
RNG_HandleTypeDef hrng;

/* Milliseconds since start. The host advances it with the rendered audio, so the
   sequencer's internal clock runs in audio time, not wall-clock time. */
volatile uint32_t systick_ticks;

/* Normally in AudioCodecManager.c: the DMA ping-pong buffers. */
int16_t dma_buffer[OUTPUT_DMA_SIZE * 4];
int16_t dma_buffer2[OUTPUT_DMA_SIZE * 4];
volatile uint8_t bCurrentSampleValid;
int CodecInit(void) { return 0; }

uint32_t HAL_RCC_GetHCLKFreq(void) { return 216000000u; }
uint32_t HAL_GetTick(void) { return systick_ticks; }
void HAL_Delay(uint32_t ms) { (void)ms; }
HAL_StatusTypeDef HAL_TIM_Base_Start_IT(TIM_HandleTypeDef *h) { (void)h; return HAL_OK; }
HAL_StatusTypeDef HAL_TIM_Base_Stop_IT(TIM_HandleTypeDef *h) { (void)h; return HAL_OK; }
HAL_StatusTypeDef HAL_TIM_Base_Start(TIM_HandleTypeDef *h) { (void)h; return HAL_OK; }
HAL_StatusTypeDef HAL_TIM_Base_Stop(TIM_HandleTypeDef *h) { (void)h; return HAL_OK; }
GPIO_PinState HAL_GPIO_ReadPin(GPIO_TypeDef *port, uint16_t pin) { return (port->IDR & pin) ? GPIO_PIN_SET : GPIO_PIN_RESET; }
void HAL_GPIO_WritePin(GPIO_TypeDef *port, uint16_t pin, GPIO_PinState s) { if (s) port->ODR |= pin; else port->ODR &= ~pin; }

/* The hardware RNG: xorshift32, seeded the same every start so renders are repeatable. */
static uint32_t rng_state = 0x2545F491u;
uint32_t HAL_RNG_GetRandomNumber(RNG_HandleTypeDef *h)
{
    (void)h;
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}
HAL_StatusTypeDef HAL_RNG_GenerateRandomNumber(RNG_HandleTypeDef *h, uint32_t *out) { *out = HAL_RNG_GetRandomNumber(h); return HAL_OK; }

/* Faders: the hardware has one volume fader per voice. Fully up on desktop. */
float adc_getFaderVolume(uint8_t idx) { (void)idx; return 1.0f; }

/* Buttons and screensaver */
volatile uint16_t buttonHandler_originalParameter[2];
uint8_t buttonHandler_originalValue[2];
uint8_t buttonHandler_resetLock1, buttonHandler_resetLock2;
static uint8_t button_mode;
int8_t buttonHandler_getArmedAutomationStep(void) { return -1; }
uint8_t buttonHandler_getMode(void) { return button_mode; }
void buttonHandler_setMode(uint8_t mode) { button_mode = mode; }
void buttonHandler_muteVoice(uint8_t voice, uint8_t isMuted) { (void)voice; (void)isMuted; }
void buttonHandler_setRunStopState(uint8_t running) { (void)running; }
void buttonHandler_showMuteLEDs(void) {}
volatile uint8_t screensaver_Active;
void screensaver_touch(void) {}

/* LCD */
uint8_t lcd_process_display_interrupt;
void lcd_clear(void) {}
void lcd_home(void) {}
void lcd_setcursor(uint8_t x, uint8_t y) { (void)x; (void)y; }
void lcd_string(const char *s) { (void)s; }
uint8_t lcd_data_nonBlock(uint8_t d) { (void)d; return 1; }
uint8_t lcd_setcursor_nonBlock(uint8_t x, uint8_t y) { (void)x; (void)y; return 1; }
uint8_t lcd_turnOn_nonblock(uint8_t on, uint8_t cursor) { (void)on; (void)cursor; return 1; }

/* LEDs */
void led_blinkHandler(void) {}
void led_clearActive_step(void) {}
void led_clearAllBlinkLeds(void) {}
void led_clearSequencerLeds(void) {}
uint8_t led_idx2StepLed(uint8_t idx) { return idx; }
void led_initPatternSelectLeds(void) {}
void led_pulseLed(uint8_t n) { (void)n; }
void led_resetBlinkTimer(void) {}
void led_setActive_step(uint8_t n) { (void)n; }
void led_setActiveSelectButton(uint8_t n) { (void)n; }
void led_setActiveVoice(uint8_t n) { (void)n; }
void led_setActiveVoiceLeds(uint8_t n) { (void)n; }
void led_setBlinkLed(const uint8_t n, const uint8_t on) { (void)n; (void)on; }
void led_setMode2(uint8_t s) { (void)s; }
void led_setValue(uint8_t v, uint8_t n) { (void)v; (void)n; }
void led_updateSeqLeds(void) {}

/* Trigger and clock jacks */
uint8_t trigger_clockReceived, trigger_dividerClockOut1, trigger_prescalerClockInput;
void trigger_clockTick(uint8_t onOff, uint8_t cnt) { (void)onOff; (void)cnt; }
void trigger_reset(uint8_t v) { (void)v; }

/* MIDI DIN / USB and the front panel link. MIDI from the host goes straight to the parser. */
uint8_t midi_process_block;
void uart_checkAndParse(void) {}
void uart_clearFrontFifo(void) {}
void uart_processMidi(void) {}
/* The sequencer's replies to the menu (step values, pattern info) loop straight back, as the
   LXR-02's Uart.c does: front panel and sound engine are one chip. */
void frontPanel_parseData(uint8_t data);
void uart_sendFrontpanelByte(uint8_t d) { frontPanel_parseData(d); }
void uart_sendFrontpanelSysExByte(uint8_t d) { (void)d; }
void uart_sendMidi(MidiMsg m) { (void)m; }
void usb_sendMidi(MidiMsg m) { (void)m; }
void usb_tick(void) {}
