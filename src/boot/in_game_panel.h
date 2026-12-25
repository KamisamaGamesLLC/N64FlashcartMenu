/**
 * @file in_game_panel.h
 * @brief Opt-in in-game panel install helpers.
 * @ingroup boot
 */

#ifndef IN_GAME_PANEL_H__
#define IN_GAME_PANEL_H__

#include <stdbool.h>
#include <stdint.h>

#define IN_GAME_PANEL_ADDRESS 0x807D0000u
#define IN_GAME_PANEL_MAGIC 0x504E4C31u

bool in_game_panel_supported(void);
bool in_game_panel_install(bool cheats_available);
void in_game_panel_install_art(const uint16_t *pixels, int width, int height);

#endif /* IN_GAME_PANEL_H__ */
