/* Desktop stand-in for the STM32 HAL: just the types and calls the engine touches. */
#pragma once
#include <stdint.h>

#ifndef __STATIC_INLINE
#define __STATIC_INLINE static inline
#endif
#ifndef __IO
#define __IO volatile
#endif

typedef enum { HAL_OK = 0, HAL_ERROR, HAL_BUSY, HAL_TIMEOUT } HAL_StatusTypeDef;
typedef struct { int unused; } I2S_HandleTypeDef;
typedef struct { int unused; } UART_HandleTypeDef;
typedef struct { int unused; } TIM_HandleTypeDef;
typedef struct { int unused; } RNG_HandleTypeDef;

typedef struct { uint32_t CTRL; uint32_t CYCCNT; } DWT_Type;
extern DWT_Type lexy_dwt;
#define DWT (&lexy_dwt)
typedef struct { uint32_t FPDSCR; } FPU_Type;
extern FPU_Type lexy_fpu;
#define FPU (&lexy_fpu)
#define FPU_FPDSCR_FZ_Msk (1u << 24)

#define I2S_AUDIOFREQ_44K 44100u

#define __HAL_TIM_DISABLE_IT(h, it) ((void)0)
#define __HAL_TIM_ENABLE_IT(h, it) ((void)0)
#define __HAL_TIM_SetCounter(h, v) ((void)0)
#define TIM_IT_UPDATE 0
#define __disable_irq() ((void)0)
#define __enable_irq() ((void)0)

typedef struct { int unused; } SPI_HandleTypeDef;
typedef struct { uint32_t IDR, ODR, BSRR; } GPIO_TypeDef;
extern GPIO_TypeDef lexy_gpio[11];
#define GPIOA (&lexy_gpio[0])
#define GPIOB (&lexy_gpio[1])
#define GPIOC (&lexy_gpio[2])
#define GPIOD (&lexy_gpio[3])
#define GPIOE (&lexy_gpio[4])
#define GPIO_PIN_0 0x0001u
#define GPIO_PIN_1 0x0002u
#define GPIO_PIN_2 0x0004u
#define GPIO_PIN_3 0x0008u
#define GPIO_PIN_4 0x0010u
#define GPIO_PIN_5 0x0020u
#define GPIO_PIN_6 0x0040u
#define GPIO_PIN_7 0x0080u
#define GPIO_PIN_8 0x0100u
typedef enum { GPIO_PIN_RESET = 0, GPIO_PIN_SET } GPIO_PinState;
GPIO_PinState HAL_GPIO_ReadPin(GPIO_TypeDef *port, uint16_t pin);
void HAL_GPIO_WritePin(GPIO_TypeDef *port, uint16_t pin, GPIO_PinState state);
HAL_StatusTypeDef HAL_TIM_Base_Start_IT(TIM_HandleTypeDef *h);
HAL_StatusTypeDef HAL_TIM_Base_Stop_IT(TIM_HandleTypeDef *h);
HAL_StatusTypeDef HAL_TIM_Base_Start(TIM_HandleTypeDef *h);
HAL_StatusTypeDef HAL_TIM_Base_Stop(TIM_HandleTypeDef *h);
void HAL_Delay(uint32_t ms);

/* Q (saturation) flag readout, used by the firmware after QADD/SSAT sequences. */
typedef union { struct { uint32_t _reserved0:27; uint32_t Q:1; uint32_t V:1; uint32_t C:1; uint32_t Z:1; uint32_t N:1; } b; uint32_t w; } APSR_Type;
static inline uint32_t __get_APSR(void) { return 0; }

/* CMSIS: saturate to a signed n-bit value (the operand is converted to int32 first, as the asm constraint does). */
static inline int32_t lexy_ssat(int32_t v, int bits) {
    const int32_t max = (int32_t)((1u << (bits - 1)) - 1), min = -max - 1;
    return v > max ? max : (v < min ? min : v);
}
#define __SSAT(ARG1, ARG2) lexy_ssat((int32_t)(ARG1), (ARG2))
#define __PKHBT(ARG1, ARG2, ARG3) ((((uint32_t)(ARG1)) & 0x0000FFFFUL) | ((((uint32_t)(ARG2)) << (ARG3)) & 0xFFFF0000UL))
/* ARM's CLZ returns 32 for 0; the builtin is undefined there. */
#define __CLZ(x) ((uint8_t)((x) ? __builtin_clz((uint32_t)(x)) : 32))

uint32_t HAL_RCC_GetHCLKFreq(void);
uint32_t HAL_GetTick(void);
HAL_StatusTypeDef HAL_RNG_GenerateRandomNumber(RNG_HandleTypeDef *h, uint32_t *out);
uint32_t HAL_RNG_GetRandomNumber(RNG_HandleTypeDef *h);

/* CMSIS SIMD intrinsics: two signed 16-bit lanes, saturating. */
static inline int16_t lexy_sat16(int32_t v) { return v > 32767 ? 32767 : (v < -32768 ? -32768 : (int16_t)v); }
static inline uint32_t __QADD16(uint32_t a, uint32_t b) {
    uint16_t lo = (uint16_t)lexy_sat16((int32_t)(int16_t)a + (int16_t)b);
    uint16_t hi = (uint16_t)lexy_sat16((int32_t)(int16_t)(a >> 16) + (int16_t)(b >> 16));
    return ((uint32_t)hi << 16) | lo;
}
static inline uint32_t __QSUB16(uint32_t a, uint32_t b) {
    uint16_t lo = (uint16_t)lexy_sat16((int32_t)(int16_t)a - (int16_t)b);
    uint16_t hi = (uint16_t)lexy_sat16((int32_t)(int16_t)(a >> 16) - (int16_t)(b >> 16));
    return ((uint32_t)hi << 16) | lo;
}
