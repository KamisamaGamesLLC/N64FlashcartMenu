#include <stdlib.h>
#include <string.h>

#include "card_name.h"
#include "panel_art.h"
#include "ui_theme.h"

static uint16_t art_pixels[PANEL_ART_WIDTH * PANEL_ART_HEIGHT];
static bool art_ready = false;

static uint16_t rgba16_from_rgba32(uint32_t pixel) {
    uint8_t r = (pixel >> 24) & 0xFF;
    uint8_t g = (pixel >> 16) & 0xFF;
    uint8_t b = (pixel >> 8) & 0xFF;
    return (uint16_t) (((r >> 3) << 11) | ((g >> 3) << 6) | ((b >> 3) << 1) | 1);
}

void panel_art_clear(void) {
    art_ready = false;
}

bool panel_art_ready(void) {
    return art_ready;
}

const uint16_t *panel_art_pixels(void) {
    return art_pixels;
}

void panel_art_capture_surface(surface_t *image) {
    if ((image == NULL) || (image->buffer == NULL) || (image->width == 0) || (image->height == 0)) {
        return;
    }

    for (int y = 0; y < PANEL_ART_HEIGHT; y++) {
        int src_y = (y * image->height) / PANEL_ART_HEIGHT;
        for (int x = 0; x < PANEL_ART_WIDTH; x++) {
            int src_x = (x * image->width) / PANEL_ART_WIDTH;
            uint16_t pixel = 0x0001;
            if (surface_get_format(image) == FMT_RGBA16) {
                pixel = ((uint16_t *) image->buffer)[src_y * (image->stride / 2) + src_x];
            } else if (surface_get_format(image) == FMT_RGBA32) {
                pixel = rgba16_from_rgba32(((uint32_t *) image->buffer)[src_y * (image->stride / 4) + src_x]);
            }
            art_pixels[y * PANEL_ART_WIDTH + x] = pixel | 1;
        }
    }
    art_ready = true;
}

void panel_art_capture_name(const char *filename, const char *header_title, const char *game_code) {
    char label[64];
    surface_t *surface;

    card_display_name(filename, header_title, game_code, label, sizeof(label));
    surface = card_name_render(PANEL_ART_WIDTH, PANEL_ART_HEIGHT, label);
    if (surface == NULL) {
        panel_art_capture_emblem();
        return;
    }
    panel_art_capture_surface(surface);
    surface_free(surface);
    free(surface);
}

void panel_art_capture_emblem(void) {
    sprite_t *emblem = ui_theme_emblem();

    panel_art_clear();
    if ((emblem == NULL) || (emblem->width == 0) || (emblem->height == 0)) {
        return;
    }

    surface_t surface = sprite_get_pixels(emblem);
    panel_art_capture_surface(&surface);
}
