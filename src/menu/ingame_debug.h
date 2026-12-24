#ifndef INGAME_DEBUG_H__
#define INGAME_DEBUG_H__

#include <stdbool.h>
#include "menu_state.h"

bool expansion_pak_present(void);
const char *ingame_feature_block_reason(menu_t *menu, bool setting_enabled);
void ingame_debug_write(menu_t *menu, const char *feature, bool armed, const char *reason);

#endif
