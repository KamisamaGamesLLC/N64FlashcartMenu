#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <libdragon.h>

#include "game_background.h"
#include "png_decoder.h"
#include "rom_info.h"
#include "ui_theme.h"
#include "ui_components.h"
#include "ui_components/constants.h"
#include "utils/fs.h"

#define SCREENSHOT_MAX_WIDTH 320
#define SCREENSHOT_MAX_HEIGHT 240
#define BROWSER_DEBOUNCE_MS 300

static surface_t *shot = NULL;
static char cached_path[512];
static char pending_path[512];
static uint64_t pending_since_ms = 0;
static bool decode_busy = false;

static void screenshot_done(png_err_t err, surface_t *decoded, void *callback_data) {
    (void) callback_data;
    decode_busy = false;
    if ((err != PNG_OK) || (decoded == NULL)) {
        return;
    }
    if (shot) {
        surface_free(shot);
        free(shot);
    }
    shot = decoded;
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
    for (int i = 0; i < 20; i++) {
        if (title[i] == '\0') {
            break;
        }
    }
    for (int i = 19; i >= 0; i--) {
        if ((title[i] == ' ') || (title[i] == '\0')) {
            title[i] = '\0';
        } else {
            break;
        }
    }
    memcpy(game_code, &header[0x3B], 4);
    game_code[4] = '\0';
    return true;
}

static bool resolve_screenshot_path(menu_t *menu, const char *rom_path, char *out, size_t out_size) {
    char game_code[5];
    char title[21];
    path_t *dir;
    const char *resolved;

    if (!read_rom_identity(rom_path, game_code, title)) {
        return false;
    }

    dir = rom_info_resolve_metadata_directory(menu->storage_prefix, METADATA_BASE_DIRECTORY, game_code, title, NULL);
    path_push(dir, "screenshot.png");
    resolved = path_get(dir);
    if ((resolved == NULL) || !file_exists((char *) resolved)) {
        path_free(dir);
        return false;
    }
    snprintf(out, out_size, "%s", resolved);
    path_free(dir);
    return true;
}

static void request_screenshot(const char *path) {
    if (decode_busy || (path == NULL)) {
        return;
    }
    if ((cached_path[0] != '\0') && (strcmp(cached_path, path) == 0) && (shot != NULL)) {
        return;
    }
    if (png_decoder_start((char *) path, SCREENSHOT_MAX_WIDTH, SCREENSHOT_MAX_HEIGHT, screenshot_done, NULL) == PNG_OK) {
        decode_busy = true;
        snprintf(cached_path, sizeof(cached_path), "%s", path);
    }
}

void game_background_clear(void) {
    pending_path[0] = '\0';
    cached_path[0] = '\0';
    if (shot) {
        surface_free(shot);
        free(shot);
        shot = NULL;
    }
}

void game_background_draw_rom(menu_t *menu, const char *rom_path, bool debounce) {
    char path[512];
    bool have_path;

    if ((menu == NULL) || (rom_path == NULL) || (ui_theme_get() != UI_THEME_KAMISAMA_CARD)) {
        ui_components_background_draw();
        return;
    }

    have_path = resolve_screenshot_path(menu, rom_path, path, sizeof(path));
    if (!have_path) {
        ui_components_background_draw();
        return;
    }

    if (debounce) {
        uint64_t now = get_ticks_ms();
        if (strcmp(pending_path, path) != 0) {
            snprintf(pending_path, sizeof(pending_path), "%s", path);
            pending_since_ms = now;
        }
        if ((now - pending_since_ms) < BROWSER_DEBOUNCE_MS) {
            if ((shot != NULL) && (strcmp(cached_path, path) == 0)) {
                /* keep showing the cached shot for this same game */
            } else {
                ui_components_background_draw();
                return;
            }
        }
    }

    request_screenshot(path);

    if ((shot == NULL) || (strcmp(cached_path, path) != 0)) {
        ui_components_background_draw();
        return;
    }

    rdpq_clear(ui_theme()->background);
    rdpq_mode_push();
    rdpq_set_mode_copy(false);
    rdpq_tex_blit(shot, DISPLAY_CENTER_X, DISPLAY_CENTER_Y, &(rdpq_blitparms_t) {
        .cx = shot->width / 2,
        .cy = shot->height / 2,
        .scale_x = 2.0f,
        .scale_y = 2.0f,
    });
    rdpq_mode_pop();

    rdpq_mode_push();
    rdpq_set_mode_standard();
    rdpq_set_prim_color(RGBA32(0x00, 0x00, 0x00, 0xA0));
    rdpq_mode_combiner(RDPQ_COMBINER_FLAT);
    rdpq_mode_blender(RDPQ_BLENDER_MULTIPLY);
    rdpq_fill_rectangle(0, 0, DISPLAY_WIDTH, DISPLAY_HEIGHT);
    rdpq_mode_pop();
}
