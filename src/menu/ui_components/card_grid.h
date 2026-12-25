#ifndef CARD_GRID_H__
#define CARD_GRID_H__

#include "../menu_state.h"

#define CARD_GRID_COLUMNS 3
#define CARD_GRID_ROWS 2
#define CARD_GRID_PAGE (CARD_GRID_COLUMNS * CARD_GRID_ROWS)

typedef struct {
    const char *name;
    entry_type_t type;
    const char *rom_path;
    bool favorite;
} card_grid_item_t;

bool card_grid_active(menu_t *menu);
int card_grid_move(int selected, int count, int dx, int dy);
void card_grid_draw(menu_t *menu, const card_grid_item_t *items, int count, int selected);
void card_grid_free(void);

#endif
