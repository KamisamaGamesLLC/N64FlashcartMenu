#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "card_name.h"
#include "fonts.h"
#include "ui_theme.h"

static void strip_tag(char *text, char open, char close) {
    char *start = strchr(text, open);
    while (start) {
        char *end = strchr(start, close);
        if (!end) {
            break;
        }
        memmove(start, end + 1, strlen(end + 1) + 1);
        start = strchr(text, open);
    }
}

static void clean_filename(const char *filename, char *out, size_t out_size) {
    size_t len;
    snprintf(out, out_size, "%s", filename ? filename : "");
    len = strlen(out);
    if (len > 4) {
        char *dot = strrchr(out, '.');
        if (dot && ((len - (size_t) (dot - out)) <= 5)) {
            *dot = '\0';
        }
    }
    strip_tag(out, '(', ')');
    strip_tag(out, '[', ']');
    for (char *p = out; *p; p++) {
        if (*p == '_') {
            *p = ' ';
        }
    }
    while (out[0] == ' ') {
        memmove(out, out + 1, strlen(out));
    }
    len = strlen(out);
    while ((len > 0) && (out[len - 1] == ' ')) {
        out[--len] = '\0';
    }
}

static bool looks_readable(const char *text) {
    int letters = 0;
    int spaces = 0;
    if ((text == NULL) || (text[0] == '\0')) {
        return false;
    }
    for (const char *p = text; *p; p++) {
        if (isalpha((unsigned char) *p)) {
            letters++;
        } else if (*p == ' ') {
            spaces++;
        }
    }
    return (letters >= 3) && ((spaces > 0) || (letters >= 8));
}

void card_display_name(const char *filename, const char *header_title, const char *game_code, char *out, size_t out_size) {
    char cleaned[96];
    bool hack = game_code && (game_code[1] == 'E') && (game_code[2] == 'D');

    clean_filename(filename, cleaned, sizeof(cleaned));
    if (hack || !looks_readable(header_title)) {
        snprintf(out, out_size, "%s", cleaned[0] ? cleaned : (header_title ? header_title : "Unknown"));
        return;
    }
    if (looks_readable(cleaned) && (strlen(cleaned) > strlen(header_title) + 2)) {
        snprintf(out, out_size, "%s", cleaned);
        return;
    }
    snprintf(out, out_size, "%s", header_title);
}

static int heading_font(void) {
    return rdpq_text_get_font(FNT_HEADING) ? FNT_HEADING : FNT_DEFAULT;
}

static void draw_wrapped_name(int x, int y, int w, int h, const char *name) {
    int fonts[3] = {
        rdpq_text_get_font(FNT_CARD) ? FNT_CARD : heading_font(),
        rdpq_text_get_font(FNT_CARD_SMALL) ? FNT_CARD_SMALL : FNT_DEFAULT,
        FNT_DEFAULT,
    };
    int chosen = fonts[0];
    rdpq_paragraph_t *layout = NULL;

    for (int i = 0; i < 3; i++) {
        int nbytes = 0;
        layout = rdpq_paragraph_build(&(rdpq_textparms_t) {
            .width = w - 10,
            .height = h - 8,
            .align = ALIGN_CENTER,
            .valign = VALIGN_CENTER,
            .wrap = WRAP_WORD,
        }, fonts[i], name, &nbytes);
        if (layout && (layout->nlines <= 3) && ((layout->bbox.y1 - layout->bbox.y0) <= (h - 8))) {
            chosen = fonts[i];
            break;
        }
        if (layout) {
            rdpq_paragraph_free(layout);
            layout = NULL;
        }
    }
    if (layout == NULL) {
        int nbytes = 0;
        layout = rdpq_paragraph_build(&(rdpq_textparms_t) {
            .width = w - 10,
            .height = h - 8,
            .align = ALIGN_CENTER,
            .valign = VALIGN_CENTER,
            .wrap = WRAP_ELLIPSES,
        }, chosen, name, &nbytes);
    }
    if (layout) {
        rdpq_paragraph_render(layout, x + 5, y + 4);
        rdpq_paragraph_free(layout);
    }
}

void card_name_draw(int x, int y, int w, int h, const char *name) {
    sprite_t *emblem = ui_theme_emblem();

    rdpq_set_mode_fill(RGBA32(0x2A, 0x0E, 0x14, 0xFF));
    rdpq_fill_rectangle(x, y, x + w, y + h);
    if (emblem) {
        float scale = 1.0f;
        int draw_w = emblem->width;
        int draw_h = emblem->height;
        if ((draw_w > (w - 16)) || (draw_h > (h - 16))) {
            float sx = (float) (w - 16) / (float) draw_w;
            float sy = (float) (h - 16) / (float) draw_h;
            scale = (sx < sy) ? sx : sy;
            draw_w = (int) (emblem->width * scale);
            draw_h = (int) (emblem->height * scale);
        }
        rdpq_mode_push();
        rdpq_set_mode_standard();
        rdpq_mode_alphacompare(1);
        rdpq_mode_blender(RDPQ_BLENDER_MULTIPLY);
        rdpq_set_prim_color(RGBA32(0xFF, 0xFF, 0xFF, 0x50));
        rdpq_sprite_blit(emblem, x + (w / 2) - (draw_w / 2), y + (h / 2) - (draw_h / 2), &(rdpq_blitparms_t) {
            .scale_x = scale,
            .scale_y = scale,
        });
        rdpq_mode_pop();
    } else {
        int cx = x + (w / 2);
        int cy = y + (h / 2);
        rdpq_set_mode_fill(RGBA32(0xE0, 0xB0, 0x60, 0x40));
        rdpq_fill_rectangle(cx - 16, cy - 16, cx + 16, cy - 14);
        rdpq_fill_rectangle(cx - 16, cy + 14, cx + 16, cy + 16);
        rdpq_fill_rectangle(cx - 16, cy - 16, cx - 14, cy + 16);
        rdpq_fill_rectangle(cx + 14, cy - 16, cx + 16, cy + 16);
    }
    draw_wrapped_name(x, y, w, h, name ? name : "");
}

surface_t *card_name_render(int w, int h, const char *name) {
    surface_t *surface = calloc(1, sizeof(surface_t));
    if (surface == NULL) {
        return NULL;
    }
    *surface = surface_alloc(FMT_RGBA16, w, h);
    if (surface->buffer == NULL) {
        free(surface);
        return NULL;
    }
    rdpq_attach(surface, NULL);
    card_name_draw(0, 0, w, h, name);
    rdpq_detach_wait();
    return surface;
}
