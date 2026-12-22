/**
 * @file in_game_panel.h
 * @brief In-game panel scaffolding. Not installed at boot.
 * @ingroup boot
 */

#ifndef IN_GAME_PANEL_H__
#define IN_GAME_PANEL_H__

#include <stdbool.h>

/**
 * @brief Return whether a working in-game panel is available.
 *
 * Always false in this tree. See docs/23_in_game_panel.md.
 */
bool in_game_panel_supported(void);

/**
 * @brief Attempt to install the in-game panel hook.
 *
 * Currently a no-op that returns false. boot() does not call this.
 */
bool in_game_panel_install(void);

#endif /* IN_GAME_PANEL_H__ */
