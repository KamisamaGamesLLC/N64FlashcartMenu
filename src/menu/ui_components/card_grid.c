#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "card_grid.h"
#include "../card_name.h"
#include "../fonts.h"
#include "../png_decoder.h"
#include "../rom_info.h"
#include "../ui_theme.h"
#include "constants.h"
#include "utils/fs.h"

#define CARD_ART_W 158
#define CARD_ART_H 112
#define CARD_TILE_W 176
#define CARD_TILE_H 142
#define CARD_CACHE_MAX 12
#define CARD_DEBOUNCE_MS 140

typedef struct {
    char path[256];
    surface_t *image;
    char label[64];
    bool missing;
    uint32_t used;
} card_cache_t;

static card_cache_t cache[CARD_CACHE_MAX];
static int cache_limit = 6;
static bool decode_busy = false;
static char decode_path[256];
static int last_selected = -1;
static uint64_t selection_changed_ms = 0;
static uint32_t use_clock = 1;

static bool read_rom_identity(const char *rom_path, char game_code[5], char title[21]) {
    FILE *file = fopen(rom_path, "rb");
    uint8_t header[64];

    if (file == NULL) {
        return false;
    }
    if (fread(header, 1, sizeof(header), file) != sizeof(header)) {
        fclose(file);
        return false;
    }
    fclose(file);

    if ((header[0] == 0x37) && (header[1] == 0x80)) {
        for (int i = 0; i < 64; i += 2) {
            uint8_t tmp = header[i];
            header[i] = header[i + 1];
            header[i + 1] = tmp;
        }
    } else if ((header[0] == 0x40) && (header[1] == 0x12)) {
        for (int i = 0; i < 64; i += 4) {
            uint8_t a = header[i];
            uint8_t b = header[i + 1];
            header[i] = header[i + 3];
            header[i + 1] = header[i + 2];
            header[i + 2] = b;
            header[i + 3] = a;
        }
    } else if (!((header[0] == 0x80) && (header[1] == 0x37))) {
        return false;
    }

    memcpy(title, &header[0x20], 20);
    title[20] = '\0';
    for (int i = 19; i >= 0; i--) {
        if ((title[i] == ' ') || (title[i] == '\0')) {
            title[i] = '\0';
        } else {
            break;
        }
    }
    memcpy(game_code, &header[0x3B], 4);
    game_code[4] = '\0';
    return game_code[0] != '\0';
}

static bool resolve_art_path(menu_t *menu, const char *rom_path, char *out, size_t out_size) {
    char game_code[5];
    char title[21];
    path_t *dir;

    if (!read_rom_identity(rom_path, game_code, title)) {
        return false;
    }
    dir = rom_info_resolve_metadata_directory(menu->storage_prefix, METADATA_BASE_DIRECTORY, game_code, title, NULL);
    path_push(dir, "boxart_front.png");
    if (!file_exists(path_get(dir))) {
        path_free(dir);
        return false;
    }
    snprintf(out, out_size, "%s", path_get(dir));
    path_free(dir);
    return true;
}

static void cache_release(card_cache_t *slot) {
    if (slot->image) {
        rspq_wait();
        surface_free(slot->image);
        free(slot->image);
        slot->image = NULL;
    }
    slot->path[0] = '\0';
    slot->missing = false;
}

void card_grid_free(void) {
    if (decode_busy) {
        png_decoder_abort();
        decode_busy = false;
    }
    for (int i = 0; i < CARD_CACHE_MAX; i++) {
        cache_release(&cache[i]);
    }
}

static card_cache_t *cache_find(const char *path) {
    for (int i = 0; i < cache_limit; i++) {
        if (cache[i].path[0] && (strcmp(cache[i].path, path) == 0)) {
            cache[i].used = use_clock++;
            return &cache[i];
        }
    }
    return NULL;
}

static card_cache_t *cache_slot(void) {
    card_cache_t *oldest = &cache[0];
    for (int i = 0; i < cache_limit; i++) {
        if (cache[i].path[0] == '\0') {
            return &cache[i];
        }
        if (cache[i].used < oldest->used) {
            oldest = &cache[i];
        }
    }
    cache_release(oldest);
    return oldest;
}

static void decode_done(png_err_t err, surface_t *decoded, void *callback_data) {
    card_cache_t *slot = cache_slot();
    (void) callback_data;
    decode_busy = false;
    snprintf(slot->path, sizeof(slot->path), "%s", decode_path);
    slot->used = use_clock++;
    if ((err != PNG_OK) || (decoded == NULL)) {
        slot->missing = true;
        slot->image = NULL;
        return;
    }
    slot->missing = false;
    slot->image = decoded;
}

bool card_grid_active(menu_t *menu) {
    return menu && (ui_theme_get() == UI_THEME_KAMISAMA_CARD) && menu->settings.browser_grid;
}

int card_grid_move(int selected, int count, int dx, int dy) {
    int next = selected + dx + (dy * CARD_GRID_COLUMNS);
    if (count <= 0) {
        return 0;
    }
    if (next < 0) {
        next = 0;
    }
    if (next >= count) {
        next = count - 1;
    }
    return next;
}

static void request_visible_art(menu_t *menu, const card_grid_item_t *items, int count, int selected) {
    int page = selected / CARD_GRID_PAGE;
    int first = page * CARD_GRID_PAGE;
    int last = first + CARD_GRID_PAGE;
    uint64_t now = get_ticks_ms();

    cache_limit = is_memory_expanded() ? CARD_CACHE_MAX : CARD_GRID_PAGE;
    if (selected != last_selected) {
        last_selected = selected;
        selection_changed_ms = now;
    }
    if (decode_busy || ((now - selection_changed_ms) < CARD_DEBOUNCE_MS)) {
        return;
    }
    if (last > count) {
        last = count;
    }
    /* Current page first, then one adjacent page when Expansion Pak cache allows it. */
    for (int pass = 0; pass < (is_memory_expanded() ? 2 : 1); pass++) {
        int start = first;
        int end = last;
        if (pass == 1) {
            start = first + CARD_GRID_PAGE;
            end = start + CARD_GRID_PAGE;
            if (start >= count) {
                start = first - CARD_GRID_PAGE;
                end = first;
            }
        }
        if (start < 0) {
            start = 0;
        }
        if (end > count) {
            end = count;
        }
        for (int i = start; i < end; i++) {
            char path[256];
            if ((items[i].type != ENTRY_TYPE_ROM) || (items[i].rom_path == NULL)) {
                continue;
            }
            if (!resolve_art_path(menu, items[i].rom_path, path, sizeof(path))) {
                continue;
            }
            if (cache_find(path)) {
                continue;
            }
            snprintf(decode_path, sizeof(decode_path), "%s", path);
            if (png_decoder_start(decode_path, CARD_ART_W, CARD_ART_H, decode_done, NULL) == PNG_OK) {
                decode_busy = true;
                return;
            }
        }
    }
}

static void draw_placeholder(int x, int y, int w, int h, const char *label) {
    const ui_theme_t *theme = ui_theme();
    sprite_t *emblem = ui_theme_emblem();

    rdpq_set_mode_fill(theme->panel);
    rdpq_fill_rectangle(x, y, x + w, y + h);
    if (emblem) {
        rdpq_mode_push();
        rdpq_set_mode_standard();
        rdpq_mode_alphacompare(1);
        rdpq_sprite_blit(emblem, x + (w / 2) - (emblem->width / 2), y + 28, NULL);
        rdpq_mode_pop();
    }
    rdpq_text_print(
        &(rdpq_textparms_t) { .style_id = STL_DEFAULT, .align = ALIGN_CENTER, .width = w, .height = 16 },
        FNT_DEFAULT,
        x,
        y + h - 22,
        label
    );
}

static void draw_card(menu_t *menu, const card_grid_item_t *item, int x, int y, bool selected) {
    const ui_theme_t *theme = ui_theme();
    color_t border = selected ? RGBA32(0xF0, 0xD0, 0x80, 0xFF) : theme->border;
    int art_x = x + 9;
    int art_y = y + 8;
    char path[256];
    card_cache_t *slot = NULL;

    if (selected) {
        rdpq_set_mode_fill(RGBA32(0xE5, 0x53, 0x3D, 0xFF));
        rdpq_fill_rectangle(x - 2, y - 2, x + CARD_TILE_W + 2, y + CARD_TILE_H + 2);
    }
    rdpq_set_mode_fill(border);
    rdpq_fill_rectangle(x, y, x + CARD_TILE_W, y + 3);
    rdpq_fill_rectangle(x, y + CARD_TILE_H - 3, x + CARD_TILE_W, y + CARD_TILE_H);
    rdpq_fill_rectangle(x, y, x + 3, y + CARD_TILE_H);
    rdpq_fill_rectangle(x + CARD_TILE_W - 3, y, x + CARD_TILE_W, y + CARD_TILE_H);

    rdpq_set_mode_fill(theme->panel);
    rdpq_fill_rectangle(art_x, art_y, art_x + CARD_ART_W, art_y + CARD_ART_H);

    if (item->type == ENTRY_TYPE_DIR) {
        draw_placeholder(art_x, art_y, CARD_ART_W, CARD_ART_H, "FOLDER");
    } else if (item->type != ENTRY_TYPE_ROM) {
        draw_placeholder(art_x, art_y, CARD_ART_W, CARD_ART_H, "FILE");
    } else if (item->rom_path && resolve_art_path(menu, item->rom_path, path, sizeof(path)) && (slot = cache_find(path)) && slot->image) {
        int draw_w = slot->image->width;
        int draw_h = slot->image->height;
        int dx = art_x + (CARD_ART_W - draw_w) / 2;
        int dy = art_y + (CARD_ART_H - draw_h) / 2;
        rdpq_mode_push();
        rdpq_set_mode_copy(false);
        rdpq_tex_blit(slot->image, dx, dy, NULL);
        rdpq_mode_pop();
    } else {
        char game_code[5] = "";
        char title[21] = "";
        char label[64];
        char key[256];
        if (item->rom_path) {
            read_rom_identity(item->rom_path, game_code, title);
        }
        card_display_name(item->name, title, game_code, label, sizeof(label));
        snprintf(key, sizeof(key), "name:%s", item->rom_path ? item->rom_path : label);
        slot = cache_find(key);
        if ((slot == NULL) || (slot->image == NULL)) {
            surface_t *rendered = card_name_render(CARD_ART_W, CARD_ART_H, label);
            if (rendered) {
                slot = cache_slot();
                snprintf(slot->path, sizeof(slot->path), "%s", key);
                slot->image = rendered;
                slot->missing = false;
                slot->used = use_clock++;
            }
        }
        if (slot && slot->image) {
            rdpq_mode_push();
            rdpq_set_mode_copy(false);
            rdpq_tex_blit(slot->image, art_x, art_y, NULL);
            rdpq_mode_pop();
        } else {
            card_name_draw(art_x, art_y, CARD_ART_W, CARD_ART_H, label);
        }
    }

    rdpq_set_mode_fill(RGBA32(0x18, 0x08, 0x0C, 0xFF));
    rdpq_fill_rectangle(x + 3, y + CARD_TILE_H - 22, x + CARD_TILE_W - 3, y + CARD_TILE_H - 3);
    rdpq_text_print(
        &(rdpq_textparms_t) {
            .style_id = STL_DEFAULT,
            .align = ALIGN_CENTER,
            .width = CARD_TILE_W - 10,
            .height = 16,
            .wrap = WRAP_ELLIPSES,
        },
        FNT_DEFAULT,
        x + 5,
        y + CARD_TILE_H - 20,
        item->name ? item->name : ""
    );

    if (item->favorite) {
        rdpq_set_mode_fill(theme->border);
        rdpq_fill_rectangle(x + CARD_TILE_W - 16, y + 6, x + CARD_TILE_W - 8, y + 14);
    }
}

void card_grid_draw(menu_t *menu, const card_grid_item_t *items, int count, int selected) {
    int page;
    int first;
    int origin_x;
    int origin_y;

    if ((items == NULL) || (count <= 0)) {
        return;
    }
    if (selected < 0) {
        selected = 0;
    }
    request_visible_art(menu, items, count, selected);

    page = selected / CARD_GRID_PAGE;
    first = page * CARD_GRID_PAGE;
    origin_x = (DISPLAY_WIDTH - (CARD_GRID_COLUMNS * CARD_TILE_W + 16)) / 2;
    origin_y = VISIBLE_AREA_Y0 + ui_theme_header_height() + TAB_HEIGHT + 6;

    for (int i = 0; i < CARD_GRID_PAGE; i++) {
        int index = first + i;
        int col = i % CARD_GRID_COLUMNS;
        int row = i / CARD_GRID_COLUMNS;
        if (index >= count) {
            break;
        }
        draw_card(menu, &items[index], origin_x + col * (CARD_TILE_W + 8), origin_y + row * (CARD_TILE_H + 6), index == selected);
    }
}
