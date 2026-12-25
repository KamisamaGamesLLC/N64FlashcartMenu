/**
 * @file in_game_panel.c
 * @brief In-game panel scaffolding. Not installed at boot.
 * @ingroup boot
 */

#include "in_game_panel.h"

bool in_game_panel_supported(void) {
    return false;
}

bool in_game_panel_install(void) {
    return false;
}
