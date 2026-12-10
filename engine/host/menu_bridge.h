/* The firmware menu's page table, value formatting and encoder logic, for the plugin UI.
   lexy_menu_nudge changes engine state: call it from the thread that renders. The other
   functions only read constant tables. */
#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Slot `slot` (0..7) of sub page `sub` on menu page `page`: its parameter and its label id.
   Returns 0 for empty slots. */
int lexy_menu_slot(uint8_t page, uint8_t sub, uint8_t slot, uint16_t *param, uint8_t *text);
void lexy_menu_label(uint8_t text, char shortName[4], char category[17], char longName[17]);
uint16_t lexy_menu_dtype(uint16_t param);
void lexy_menu_range(uint16_t param, uint8_t *min, uint8_t *max);
void lexy_menu_format(uint16_t param, uint8_t value, char out[48]);
/* Switches to one of the kits in memory, as the hardware's Load page does. */
void lexy_menu_load_kit(uint8_t slot);
void lexy_menu_nudge(uint8_t page, uint8_t sub, uint8_t slot, int inc);

#ifdef __cplusplus
}
#endif
