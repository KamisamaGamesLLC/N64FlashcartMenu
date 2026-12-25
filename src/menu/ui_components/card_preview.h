#ifndef CARD_PREVIEW_H__
#define CARD_PREVIEW_H__

#include <rdk.h>
#include "../menu_state.h"

typedef struct {
    const char *name;
    entry_type_t type;
    const char *rom_path;
    const char *folder_path;
    bool favorite;
} card_preview_item_t;

bool card_preview_active(void);
void card_preview_draw(menu_t *menu, const card_preview_item_t *item);
void card_preview_free(void);
surface_t *card_art_load_sprite(const char *path);

#endif
