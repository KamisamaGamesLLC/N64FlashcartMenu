#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "card_preview.h"
#include "../card_name.h"
#include "../fonts.h"
#include "../png_decoder.h"
#include "../rom_info.h"
#include "../ui_theme.h"
#include "constants.h"
#include "utils/fs.h"
#include <dir.h>

#define CARD_ART_MAX 158
#define CARD_CACHE_MAX 8
#define CARD_CACHE_SMALL 3
#define CARD_DEBOUNCE_MS 350

typedef struct {
    char path[256];
    surface_t *image;
    bool missing;
    uint32_t used;
} card_cache_t;

static card_cache_t cache[CARD_CACHE_MAX];
static int cache_limit = CARD_CACHE_SMALL;
static bool decode_busy = false;
static char decode_path[256];
static char last_key[256];
static uint64_t selection_changed_ms = 0;
static uint32_t use_clock = 1;
static char folder_count_path[256];
static int folder_count = -1;
static char resolved_path[256];
static bool resolved_sprite = false;
static bool resolved_ready = false;
static char cached_label[64];

static bool navigation_held(void) {
    JOYPAD_PORT_FOREACH (i) {
        if (joypad_get_direction(i, JOYPAD_2D_DPAD | JOYPAD_2D_STICK | JOYPAD_2D_C) != JOYPAD_8WAY_NONE) {
            return true;
        }
    }
    return false;
}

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

surface_t *card_art_load_sprite(const char *path) {
    sprite_t *sprite;
    surface_t src;
    surface_t *image;
    uint8_t *dst;
    const uint8_t *src_px;
    int y;

    if ((path == NULL) || !file_exists((char *) path)) {
        return NULL;
    }
    {
        FILE *probe = fopen(path, "rb");
        uint8_t magic[4] = {0};
        long size = 0;
        if (probe == NULL) {
            return NULL;
        }
        if (fread(magic, 1, 4, probe) != 4) {
            fclose(probe);
            return NULL;
        }
        fseek(probe, 0, SEEK_END);
        size = ftell(probe);
        fclose(probe);
        if ((size < 8) || (size > 256 * 1024)) {
            return NULL;
        }
        (void) magic;
    }
    sprite = sprite_load(path);
    if (sprite == NULL) {
        return NULL;
    }
    src = sprite_get_pixels(sprite);
    if ((src.width == 0) || (src.height == 0) || (src.width > CARD_ART_MAX) || (src.height > CARD_ART_MAX) ||
        (sprite_get_format(sprite) != FMT_RGBA16)) {
        sprite_free(sprite);
        return NULL;
    }

    image = calloc(1, sizeof(surface_t));
    if (image == NULL) {
        sprite_free(sprite);
        return NULL;
    }
    *image = surface_alloc(FMT_RGBA16, src.width, src.height);
    if (image->buffer == NULL) {
        free(image);
        sprite_free(sprite);
        return NULL;
    }

    dst = (uint8_t *) image->buffer;
    src_px = (const uint8_t *) src.buffer;
    for (y = 0; y < src.height; y++) {
        memcpy(dst + (y * image->stride), src_px + (y * src.stride), (size_t) src.width * 2);
    }
    sprite_free(sprite);
    return image;
}

static bool resolve_art_path(menu_t *menu, const char *rom_path, char *out, size_t out_size, bool *sprite) {
    char game_code[5];
    char title[21];
    path_t *dir;

    *sprite = false;
    if (!read_rom_identity(rom_path, game_code, title)) {
        return false;
    }
    dir = rom_info_resolve_metadata_directory(menu->storage_prefix, METADATA_BASE_DIRECTORY, game_code, title, NULL);
    path_push(dir, "boxart_front.sprite");
    if (file_exists(path_get(dir))) {
        snprintf(out, out_size, "%s", path_get(dir));
        path_free(dir);
        *sprite = true;
        return true;
    }
    path_pop(dir);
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

void card_preview_free(void) {
    if (decode_busy) {
        png_decoder_abort();
        decode_busy = false;
    }
    for (int i = 0; i < CARD_CACHE_MAX; i++) {
        cache_release(&cache[i]);
    }
    last_key[0] = '\0';
    folder_count_path[0] = '\0';
    folder_count = -1;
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

bool card_preview_active(void) {
    return ui_theme_get() == UI_THEME_KAMISAMA_CARD;
}

static int count_folder_items(const char *path) {
    dir_t info;
    int result;
    int count = 0;

    if ((path == NULL) || (path[0] == '\0')) {
        return -1;
    }
    result = dir_findfirst(path, &info);
    while ((result == 0) && (count < 999)) {
        if ((strcmp(info.d_name, ".") != 0) && (strcmp(info.d_name, "..") != 0)) {
            count++;
        }
        result = dir_findnext(path, &info);
    }
    return count;
}

static void request_preview_art(menu_t *menu, const card_preview_item_t *item) {
    char key[256];
    char path[256];
    bool sprite = false;
    uint64_t now = get_ticks_ms();
    card_cache_t *slot;

    cache_limit = is_memory_expanded() ? CARD_CACHE_MAX : CARD_CACHE_SMALL;
    key[0] = '\0';
    if (item && item->rom_path) {
        snprintf(key, sizeof(key), "%s", item->rom_path);
    } else if (item && item->name) {
        snprintf(key, sizeof(key), "%s", item->name);
    }
    if (strcmp(key, last_key) != 0) {
        snprintf(last_key, sizeof(last_key), "%s", key);
        selection_changed_ms = now;
        folder_count = -1;
        resolved_ready = false;
        resolved_path[0] = '\0';
        cached_label[0] = '\0';
        if (decode_busy) {
            png_decoder_abort();
            decode_busy = false;
        }
    }
    if (navigation_held() || ((now - selection_changed_ms) < CARD_DEBOUNCE_MS)) {
        return;
    }

    if (item && (item->type == ENTRY_TYPE_DIR) && item->folder_path) {
        if (strcmp(folder_count_path, item->folder_path) != 0) {
            snprintf(folder_count_path, sizeof(folder_count_path), "%s", item->folder_path);
            folder_count = count_folder_items(item->folder_path);
        }
        return;
    }

    if ((item == NULL) || (item->type != ENTRY_TYPE_ROM) || (item->rom_path == NULL)) {
        return;
    }
    if (!resolved_ready) {
        if (!resolve_art_path(menu, item->rom_path, resolved_path, sizeof(resolved_path), &resolved_sprite)) {
            resolved_path[0] = '\0';
        }
        resolved_ready = true;
    }
    snprintf(path, sizeof(path), "%s", resolved_path);
    sprite = resolved_sprite;
    if (path[0] == '\0') {
        return;
    }
    if (cache_find(path)) {
        return;
    }
    if (sprite) {
        slot = cache_slot();
        snprintf(slot->path, sizeof(slot->path), "%s", path);
        slot->used = use_clock++;
        slot->image = card_art_load_sprite(path);
        slot->missing = (slot->image == NULL);
        return;
    }
    if (decode_busy) {
        return;
    }
    snprintf(decode_path, sizeof(decode_path), "%s", path);
    if (png_decoder_start(decode_path, CARD_ART_MAX, CARD_ART_MAX, decode_done, NULL) == PNG_OK) {
        decode_busy = true;
    }
}

static void draw_holo_frame(int x, int y, int w, int h) {
    rdpq_set_mode_fill(RGBA32(0xE5, 0x53, 0x3D, 0xFF));
    rdpq_fill_rectangle(x - 3, y - 3, x + w + 3, y + h + 3);
    rdpq_set_mode_fill(RGBA32(0xF0, 0xD0, 0x80, 0xFF));
    rdpq_fill_rectangle(x - 1, y - 1, x + w + 1, y + h + 1);
    rdpq_set_mode_fill(RGBA32(0xE0, 0xB0, 0x60, 0xFF));
    rdpq_fill_rectangle(x, y, x + w, y + 3);
    rdpq_fill_rectangle(x, y + h - 3, x + w, y + h);
    rdpq_fill_rectangle(x, y, x + 3, y + h);
    rdpq_fill_rectangle(x + w - 3, y, x + w, y + h);
}

static void draw_folder_icon(int x, int y) {
    rdpq_set_mode_fill(RGBA32(0xE0, 0xB0, 0x60, 0xFF));
    rdpq_fill_rectangle(x, y + 8, x + 56, y + 44);
    rdpq_fill_rectangle(x, y, x + 22, y + 12);
    rdpq_set_mode_fill(RGBA32(0xC4, 0x8A, 0x38, 0xFF));
    rdpq_fill_rectangle(x + 4, y + 14, x + 52, y + 40);
}

static const char *type_label(entry_type_t type) {
    switch (type) {
        case ENTRY_TYPE_ARCHIVE: return "ARCHIVE";
        case ENTRY_TYPE_DISK: return "DISK";
        case ENTRY_TYPE_EMULATOR: return "EMULATOR";
        case ENTRY_TYPE_IMAGE: return "IMAGE";
        case ENTRY_TYPE_MUSIC: return "MUSIC";
        case ENTRY_TYPE_ROM_PATCH: return "PATCH";
        case ENTRY_TYPE_ROM_CHEAT: return "CHEATS";
        case ENTRY_TYPE_SAVE: return "SAVE";
        case ENTRY_TYPE_TEXT: return "TEXT";
        case ENTRY_TYPE_ROM_META: return "METADATA";
        default: return "FILE";
    }
}

static void draw_caption(int x, int y, int w, int h, const char *text) {
    rdpq_set_mode_fill(RGBA32(0x18, 0x08, 0x0C, 0xFF));
    rdpq_fill_rectangle(x + 3, y + h - 24, x + w - 3, y + h - 3);
    rdpq_text_print(
        &(rdpq_textparms_t) { .align = ALIGN_CENTER, .width = w - 12, .wrap = WRAP_ELLIPSES },
        FNT_DEFAULT,
        x + 6,
        y + h - 8,
        text ? text : ""
    );
}

void card_preview_draw(menu_t *menu, const card_preview_item_t *item) {
    int pane_x0, pane_y0, pane_x1, pane_y1;
    int art_w = 158;
    int art_h = 112;
    int card_w;
    int card_h;
    int card_x;
    int card_y;
    char path[256];
    card_cache_t *slot = NULL;
    char label[64];
    char caption[80];

    if (!card_preview_active()) {
        return;
    }

    ui_theme_preview_rect(&pane_x0, &pane_y0, &pane_x1, &pane_y1);
    request_preview_art(menu, item);

    if (item && (item->type == ENTRY_TYPE_ROM) && resolved_path[0] &&
        (slot = cache_find(resolved_path)) && slot->image) {
        snprintf(path, sizeof(path), "%s", resolved_path);
        art_w = slot->image->width;
        art_h = slot->image->height;
    }

    card_w = art_w + 18;
    card_h = art_h + 36;
    if (card_w < 148) {
        card_w = 148;
    }
    card_x = pane_x0 + ((pane_x1 - pane_x0) - card_w) / 2;
    card_y = pane_y0 + ((pane_y1 - pane_y0) - card_h) / 2;
    if (card_y < pane_y0 + 4) {
        card_y = pane_y0 + 4;
    }

    draw_holo_frame(card_x, card_y, card_w, card_h);
    rdpq_set_mode_fill(ui_theme()->panel);
    rdpq_fill_rectangle(card_x + 9, card_y + 8, card_x + 9 + art_w, card_y + 8 + art_h);

    if (item == NULL) {
        card_name_draw(card_x + 9, card_y + 8, art_w, art_h, "");
        draw_caption(card_x, card_y, card_w, card_h, "");
        return;
    }

    if (item->type == ENTRY_TYPE_DIR) {
        draw_folder_icon(card_x + (card_w / 2) - 28, card_y + 28);
        if (folder_count >= 0) {
            snprintf(caption, sizeof(caption), "%d items", folder_count);
        } else {
            snprintf(caption, sizeof(caption), "Folder");
        }
        rdpq_text_print(
            &(rdpq_textparms_t) { .align = ALIGN_CENTER, .width = card_w - 16, .wrap = WRAP_ELLIPSES },
            FNT_DEFAULT,
            card_x + 8,
            card_y + 82,
            caption
        );
        draw_caption(card_x, card_y, card_w, card_h, item->name);
        return;
    }

    if (item->type != ENTRY_TYPE_ROM) {
        rdpq_text_print(
            &(rdpq_textparms_t) { .align = ALIGN_CENTER, .width = art_w },
            rdpq_text_get_font(FNT_HEADING) ? FNT_HEADING : FNT_DEFAULT,
            card_x + 9,
            card_y + 8 + (art_h / 2) - 10,
            type_label(item->type)
        );
        draw_caption(card_x, card_y, card_w, card_h, item->name);
        return;
    }

    if (slot && slot->image) {
        int dx = card_x + 9 + ((art_w - slot->image->width) / 2);
        int dy = card_y + 8 + ((art_h - slot->image->height) / 2);
        rdpq_mode_push();
        rdpq_set_mode_copy(false);
        rdpq_tex_blit(slot->image, dx, dy, NULL);
        rdpq_mode_pop();
        if (cached_label[0] == '\0') {
            char game_code[5] = "";
            char title[21] = "";
            if (item->rom_path) {
                read_rom_identity(item->rom_path, game_code, title);
            }
            card_display_name(item->name, title, game_code, cached_label, sizeof(cached_label));
        }
        draw_caption(card_x, card_y, card_w, card_h, cached_label[0] ? cached_label : item->name);
        if (item->favorite) {
            rdpq_set_mode_fill(ui_theme()->border);
            rdpq_fill_rectangle(card_x + card_w - 16, card_y + 6, card_x + card_w - 8, card_y + 14);
        }
        return;
    }

    {
        if (cached_label[0] == '\0') {
            char game_code[5] = "";
            char title[21] = "";
            if (item->rom_path) {
                read_rom_identity(item->rom_path, game_code, title);
            }
            card_display_name(item->name, title, game_code, cached_label, sizeof(cached_label));
        }
        snprintf(label, sizeof(label), "%s", cached_label[0] ? cached_label : (item->name ? item->name : ""));
        card_name_draw(card_x + 9, card_y + 8, art_w, art_h, label);
        draw_caption(card_x, card_y, card_w, card_h, label);
    }
    if (item->favorite) {
        rdpq_set_mode_fill(ui_theme()->border);
        rdpq_fill_rectangle(card_x + card_w - 16, card_y + 6, card_x + card_w - 8, card_y + 14);
    }
}
