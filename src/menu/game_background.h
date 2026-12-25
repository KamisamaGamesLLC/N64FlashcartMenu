#ifndef GAME_BACKGROUND_H__
#define GAME_BACKGROUND_H__

#include "menu_state.h"

void game_background_draw_rom(menu_t *menu, const char *rom_path, bool debounce);
void game_background_clear(void);

#endif
