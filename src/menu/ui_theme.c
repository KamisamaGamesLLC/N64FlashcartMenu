#include <stdio.h>
#include <string.h>

#include "ui_theme.h"
#include "fonts.h"
#include "ui_components/constants.h"

static ui_theme_id_t current_theme = UI_THEME_KAMISAMA_CARD;
static sprite_t *emblem = NULL;
static sprite_t *emblem_small = NULL;
static sprite_t *lockup = NULL;
static bool browser_split = false;
static const char *header_label = "COLLECTION";
static char footer_left[192];
static char footer_center[192];
static char footer_right[192];
static char footer_items[256];
static char footer_clock[40];

static const ui_theme_t themes[UI_THEME_COUNT] = {
    [UI_THEME_ORIGINAL] = {
        .name = "Original",
        .background = RGBA32(0x00, 0x00, 0x00, 0xFF),
        .background_bottom = RGBA32(0x00, 0x00, 0x00, 0xFF),
        .glow = RGBA32(0x00, 0x00, 0x00, 0x00),
        .panel = RGBA32(0x00, 0x00, 0x00, 0xFF),
        .border = RGBA32(0xFF, 0xFF, 0xFF, 0xFF),
        .text = RGBA32(0xFF, 0xFF, 0xFF, 0xFF),
        .selection = RGBA32(0x7F, 0x7F, 0x7F, 0xFF),
        .progress_bg = RGBA32(0x00, 0x00, 0x00, 0xFF),
        .progress_fill = RGBA32(0x3B, 0x7C, 0xF5, 0xFF),
        .scrollbar_bg = RGBA32(0x3F, 0x3F, 0x3F, 0xFF),
        .scrollbar_inactive = RGBA32(0x5F, 0x5F, 0x5F, 0xFF),
        .scrollbar_thumb = RGBA32(0x7F, 0x7F, 0x7F, 0xFF),
        .dialog = RGBA32(0x00, 0x00, 0x00, 0xFF),
        .tab_active_bg = RGBA32(0x6F, 0x6F, 0x6F, 0xFF),
        .tab_inactive_bg = RGBA32(0x3F, 0x3F, 0x3F, 0xFF),
        .tab_active_border = RGBA32(0xFF, 0xFF, 0xFF, 0xFF),
        .tab_inactive_border = RGBA32(0x5F, 0x5F, 0x5F, 0xFF),
        .footer = RGBA32(0x00, 0x00, 0x00, 0xFF),
        .emblem_path = NULL,
        .lockup_path = NULL,
        .gradient = false,
        .header = false,
        .footer_bar = false,
        .card_frame = false,
        .header_height = 0,
    },
    [UI_THEME_KAMISAMA] = {
        .name = "Kamisama",
        .background = RGBA32(0x11, 0x11, 0x11, 0xFF),
        .background_bottom = RGBA32(0x14, 0x10, 0x10, 0xFF),
        .glow = RGBA32(0x3A, 0x12, 0x10, 0xFF),
        .panel = RGBA32(0x18, 0x14, 0x14, 0xFF),
        .border = RGBA32(0xE5, 0x53, 0x3D, 0xFF),
        .text = RGBA32(0xFF, 0xFF, 0xFF, 0xFF),
        .selection = RGBA32(0xE5, 0x53, 0x3D, 0xFF),
        .progress_bg = RGBA32(0x22, 0x1A, 0x1A, 0xFF),
        .progress_fill = RGBA32(0xE5, 0x53, 0x3D, 0xFF),
        .scrollbar_bg = RGBA32(0x22, 0x1A, 0x1A, 0xFF),
        .scrollbar_inactive = RGBA32(0x3A, 0x2A, 0x28, 0xFF),
        .scrollbar_thumb = RGBA32(0xE8, 0x50, 0x1E, 0xFF),
        .dialog = RGBA32(0x16, 0x12, 0x12, 0xFF),
        .tab_active_bg = RGBA32(0xE5, 0x53, 0x3D, 0xFF),
        .tab_inactive_bg = RGBA32(0x22, 0x1A, 0x1A, 0xFF),
        .tab_active_border = RGBA32(0xE8, 0x50, 0x1E, 0xFF),
        .tab_inactive_border = RGBA32(0x5A, 0x32, 0x2C, 0xFF),
        .footer = RGBA32(0x16, 0x12, 0x12, 0xFF),
        .emblem_path = "rom:/menu/sprites/kamisama_emblem.sprite",
        .lockup_path = "rom:/menu/sprites/kamisama_lockup.sprite",
        .gradient = true,
        .header = true,
        .footer_bar = true,
        .card_frame = false,
        .header_height = 28,
    },
    [UI_THEME_KAMISAMA_CARD] = {
        .name = "Kamisama Card",
        .background = RGBA32(0x3A, 0x10, 0x18, 0xFF),
        .background_bottom = RGBA32(0x24, 0x0A, 0x10, 0xFF),
        .glow = RGBA32(0x5A, 0x18, 0x22, 0xFF),
        .panel = RGBA32(0x2A, 0x0E, 0x14, 0xFF),
        .border = RGBA32(0xE0, 0xB0, 0x60, 0xFF),
        .text = RGBA32(0xFF, 0xFF, 0xFF, 0xFF),
        .selection = RGBA32(0xE5, 0x53, 0x3D, 0xFF),
        .progress_bg = RGBA32(0x2A, 0x0E, 0x14, 0xFF),
        .progress_fill = RGBA32(0xE5, 0x53, 0x3D, 0xFF),
        .scrollbar_bg = RGBA32(0x2A, 0x0E, 0x14, 0xFF),
        .scrollbar_inactive = RGBA32(0x5A, 0x32, 0x28, 0xFF),
        .scrollbar_thumb = RGBA32(0xE0, 0xB0, 0x60, 0xFF),
        .dialog = RGBA32(0x2A, 0x0E, 0x14, 0xFF),
        .tab_active_bg = RGBA32(0x6A, 0x22, 0x28, 0xFF),
        .tab_inactive_bg = RGBA32(0x2A, 0x0E, 0x14, 0xFF),
        .tab_active_border = RGBA32(0xE0, 0xB0, 0x60, 0xFF),
        .tab_inactive_border = RGBA32(0x8A, 0x64, 0x38, 0xFF),
        .footer = RGBA32(0x24, 0x0A, 0x10, 0xFF),
        .emblem_path = "rom:/menu/sprites/kamisama_emblem.sprite",
        .lockup_path = "rom:/menu/sprites/kamisama_lockup.sprite",
        .gradient = true,
        .header = true,
        .footer_bar = true,
        .card_frame = true,
        .header_height = 32,
    },
};

static void unload_sprites(void) {
    if (emblem) {
        sprite_free(emblem);
        emblem = NULL;
    }
    if (emblem_small) {
        sprite_free(emblem_small);
        emblem_small = NULL;
    }
    if (lockup) {
        sprite_free(lockup);
        lockup = NULL;
    }
}

static bool rom_asset_available(const char *path) {
    FILE *file;

    if (path == NULL) {
        return false;
    }
    file = fopen(path, "rb");
    if (file == NULL) {
        debugf("[Theme] Missing asset %s\n", path);
        return false;
    }
    fclose(file);
    return true;
}

static void load_sprites(void) {
    const ui_theme_t *theme = ui_theme();
    unload_sprites();
    if (rom_asset_available(theme->emblem_path)) {
        emblem = sprite_load(theme->emblem_path);
    }
    if (theme->card_frame && rom_asset_available("rom:/menu/sprites/kamisama_emblem_small.sprite")) {
        emblem_small = sprite_load("rom:/menu/sprites/kamisama_emblem_small.sprite");
    }
    if (rom_asset_available(theme->lockup_path)) {
        lockup = sprite_load(theme->lockup_path);
    }
}

void ui_theme_init(void) {
    load_sprites();
}

void ui_theme_set(ui_theme_id_t id) {
    if ((id < 0) || (id >= UI_THEME_COUNT)) {
        id = UI_THEME_KAMISAMA_CARD;
    }
    current_theme = id;
    load_sprites();
}

ui_theme_id_t ui_theme_get(void) {
    return current_theme;
}

const ui_theme_t *ui_theme(void) {
    return &themes[current_theme];
}

sprite_t *ui_theme_emblem(void) {
    return emblem;
}

const char *ui_theme_name(ui_theme_id_t id) {
    if ((id < 0) || (id >= UI_THEME_COUNT)) {
        return themes[UI_THEME_KAMISAMA_CARD].name;
    }
    return themes[id].name;
}

int ui_theme_header_height(void) {
    return ui_theme()->header ? ui_theme()->header_height : 0;
}

void ui_theme_draw_background(void) {
    const ui_theme_t *theme = ui_theme();

    if (!theme->gradient) {
        rdpq_clear(theme->background);
        return;
    }

    rdpq_mode_push();
    rdpq_set_mode_fill(theme->background);
    rdpq_fill_rectangle(0, 0, DISPLAY_WIDTH, DISPLAY_HEIGHT / 2);
    rdpq_set_mode_fill(theme->background_bottom);
    rdpq_fill_rectangle(0, DISPLAY_HEIGHT / 2, DISPLAY_WIDTH, DISPLAY_HEIGHT);
    if (theme->card_frame) {
        rdpq_set_mode_fill(theme->glow);
        for (int y = 8; y < DISPLAY_HEIGHT; y += 18) {
            for (int x = ((y / 18) & 1) ? 8 : 0; x < DISPLAY_WIDTH; x += 18) {
                rdpq_fill_rectangle(x + 7, y, x + 11, y + 4);
                rdpq_fill_rectangle(x + 5, y + 4, x + 13, y + 8);
                rdpq_fill_rectangle(x + 7, y + 8, x + 11, y + 12);
            }
        }
        rdpq_set_mode_standard();
        rdpq_mode_combiner(RDPQ_COMBINER_FLAT);
        rdpq_mode_blender(RDPQ_BLENDER_MULTIPLY);
        rdpq_set_prim_color(RGBA32(0x10, 0x04, 0x08, 0x90));
        rdpq_fill_rectangle(0, 0, DISPLAY_WIDTH, 28);
        rdpq_fill_rectangle(0, DISPLAY_HEIGHT - 28, DISPLAY_WIDTH, DISPLAY_HEIGHT);
        rdpq_fill_rectangle(0, 0, 24, DISPLAY_HEIGHT);
        rdpq_fill_rectangle(DISPLAY_WIDTH - 24, 0, DISPLAY_WIDTH, DISPLAY_HEIGHT);
    } else {
        rdpq_set_mode_fill(theme->glow);
        rdpq_fill_rectangle(180, 150, 460, 330);
    }
    rdpq_mode_pop();
}

static void draw_corner(int x, int y, color_t color) {
    rdpq_set_mode_fill(color);
    rdpq_fill_rectangle(x, y + 4, x + 3, y + 12);
    rdpq_fill_rectangle(x + 4, y, x + 12, y + 3);
    rdpq_fill_rectangle(x + 5, y + 5, x + 9, y + 9);
}

void ui_theme_draw_art_frame(int x, int y, int width, int height) {
    const ui_theme_t *theme = ui_theme();
    if (!theme->card_frame || (width <= 0) || (height <= 0)) {
        return;
    }

    rdpq_mode_push();
    rdpq_set_mode_fill(theme->border);
    rdpq_fill_rectangle(x - 3, y - 3, x + width + 3, y - 1);
    rdpq_fill_rectangle(x - 3, y + height + 1, x + width + 3, y + height + 3);
    rdpq_fill_rectangle(x - 3, y - 1, x - 1, y + height + 1);
    rdpq_fill_rectangle(x + width + 1, y - 1, x + width + 3, y + height + 1);
    draw_corner(x - 8, y - 8, theme->border);
    rdpq_mode_pop();
}

void ui_theme_set_browser_split(bool enabled) {
    browser_split = enabled;
}

void ui_theme_set_header_label(const char *label) {
    header_label = (label && label[0]) ? label : "COLLECTION";
}

void ui_theme_list_rect(int *x0, int *y0, int *x1, int *y1) {
    int header = ui_theme_header_height();
    int full_x1 = VISIBLE_AREA_X1 - 6;
    *x0 = VISIBLE_AREA_X0 + 6;
    *y0 = VISIBLE_AREA_Y0 + header + TAB_HEIGHT + 6;
    *x1 = full_x1;
    *y1 = LAYOUT_ACTIONS_SEPARATOR_Y - 4;
    if (browser_split && ui_theme()->card_frame) {
        /* Keep the preview pane just wide enough for 158px art plus the card frame. */
        *x1 = full_x1 - 188;
    }
}

void ui_theme_preview_rect(int *x0, int *y0, int *x1, int *y1) {
    int list_x0, list_y0, list_x1, list_y1;
    bool previous = browser_split;
    browser_split = true;
    ui_theme_list_rect(&list_x0, &list_y0, &list_x1, &list_y1);
    browser_split = previous;
    *x0 = list_x1 + 8;
    *y0 = list_y0;
    *x1 = VISIBLE_AREA_X1 - 6;
    *y1 = list_y1;
}

int ui_theme_list_visible_rows(void) {
    int x0, y0, x1, y1;
    ui_theme_list_rect(&x0, &y0, &x1, &y1);
    int rows = (y1 - y0 - 8) / 18;
    if (rows < 1) {
        rows = 1;
    }
    if (rows > LIST_ENTRIES) {
        rows = LIST_ENTRIES;
    }
    return rows;
}

void ui_theme_draw_list_panel(void) {
    const ui_theme_t *theme = ui_theme();
    int x0, y0, x1, y1;

    if (!theme->card_frame) {
        return;
    }

    ui_theme_list_rect(&x0, &y0, &x1, &y1);
    rdpq_mode_push();
    rdpq_set_mode_standard();
    rdpq_set_prim_color(RGBA32(0x11, 0x11, 0x11, 0xC8));
    rdpq_mode_combiner(RDPQ_COMBINER_FLAT);
    rdpq_mode_blender(RDPQ_BLENDER_MULTIPLY);
    rdpq_fill_rectangle(x0, y0, x1, y1);
    rdpq_mode_pop();

    if (browser_split) {
        rdpq_mode_push();
        rdpq_set_mode_fill(theme->border);
        rdpq_fill_rectangle(x0, y0, x1, y0 + 2);
        rdpq_fill_rectangle(x0, y1 - 2, x1, y1);
        rdpq_fill_rectangle(x0, y0, x0 + 2, y1);
        rdpq_fill_rectangle(x1 - 2, y0, x1, y1);
        rdpq_mode_pop();
    }
}

void ui_theme_draw_header(void) {
    const ui_theme_t *theme = ui_theme();
    if (!theme->header) {
        return;
    }

    rdpq_mode_push();
    rdpq_set_mode_fill(theme->panel);
    rdpq_fill_rectangle(VISIBLE_AREA_X0, VISIBLE_AREA_Y0, VISIBLE_AREA_X1, VISIBLE_AREA_Y0 + theme->header_height);
    rdpq_set_mode_fill(theme->border);
    rdpq_fill_rectangle(VISIBLE_AREA_X0, VISIBLE_AREA_Y0 + theme->header_height - 2, VISIBLE_AREA_X1, VISIBLE_AREA_Y0 + theme->header_height);
    rdpq_mode_pop();

    if (theme->card_frame) {
        rdpq_mode_push();
        rdpq_set_mode_fill(theme->border);
        rdpq_fill_rectangle(VISIBLE_AREA_X0, VISIBLE_AREA_Y0, VISIBLE_AREA_X1, VISIBLE_AREA_Y0 + 2);
        rdpq_fill_rectangle(VISIBLE_AREA_X0, VISIBLE_AREA_Y1 - 2, VISIBLE_AREA_X1, VISIBLE_AREA_Y1);
        rdpq_fill_rectangle(VISIBLE_AREA_X0, VISIBLE_AREA_Y0, VISIBLE_AREA_X0 + 2, VISIBLE_AREA_Y1);
        rdpq_fill_rectangle(VISIBLE_AREA_X1 - 2, VISIBLE_AREA_Y0, VISIBLE_AREA_X1, VISIBLE_AREA_Y1);
        draw_corner(VISIBLE_AREA_X0 + 2, VISIBLE_AREA_Y0 + 2, theme->border);
        draw_corner(VISIBLE_AREA_X1 - 14, VISIBLE_AREA_Y0 + 2, theme->border);
        draw_corner(VISIBLE_AREA_X0 + 2, VISIBLE_AREA_Y1 - 14, theme->border);
        draw_corner(VISIBLE_AREA_X1 - 14, VISIBLE_AREA_Y1 - 14, theme->border);
        rdpq_mode_pop();
    }

    {
        sprite_t *mark = (theme->card_frame && emblem_small) ? emblem_small : emblem;
        if (mark) {
            int emblem_y = VISIBLE_AREA_Y0 + ((theme->header_height - mark->height) / 2);
            if (emblem_y < VISIBLE_AREA_Y0 + 1) {
                emblem_y = VISIBLE_AREA_Y0 + 1;
            }
            rdpq_mode_push();
            rdpq_set_mode_standard();
            rdpq_mode_alphacompare(1);
            rdpq_sprite_blit(mark, VISIBLE_AREA_X0 + 6, emblem_y, NULL);
            rdpq_mode_pop();
        }
    }

    rdpq_text_print(
        &(rdpq_textparms_t) { .style_id = STL_DEFAULT, .align = ALIGN_LEFT, .valign = VALIGN_CENTER, .width = 280, .height = theme->header_height },
        FNT_DEFAULT,
        VISIBLE_AREA_X0 + 40,
        VISIBLE_AREA_Y0,
        "Kamisama Games"
    );
    if (theme->card_frame) {
        rdpq_text_print(
            &(rdpq_textparms_t) {
                .align = ALIGN_RIGHT,
                .valign = VALIGN_CENTER,
                .width = 180,
                .height = theme->header_height,
            },
            rdpq_text_get_font(FNT_HEADING) ? FNT_HEADING : FNT_DEFAULT,
            VISIBLE_AREA_X1 - 188,
            VISIBLE_AREA_Y0,
            header_label
        );
    }
}

void ui_theme_draw_footer(void) {
    const ui_theme_t *theme = ui_theme();
    if (!theme->footer_bar) {
        return;
    }

    rdpq_mode_push();
    rdpq_set_mode_fill(theme->footer);
    rdpq_fill_rectangle(VISIBLE_AREA_X0, LAYOUT_ACTIONS_SEPARATOR_Y, VISIBLE_AREA_X1, VISIBLE_AREA_Y1);
    rdpq_set_mode_fill(theme->border);
    rdpq_fill_rectangle(VISIBLE_AREA_X0, LAYOUT_ACTIONS_SEPARATOR_Y, VISIBLE_AREA_X1, LAYOUT_ACTIONS_SEPARATOR_Y + 2);
    rdpq_mode_pop();
}

void ui_theme_footer_set(const char *items, const char *clock) {
    snprintf(footer_items, sizeof(footer_items), "%s", items ? items : "");
    snprintf(footer_clock, sizeof(footer_clock), "%s", clock ? clock : "");
}

void ui_theme_footer_note(int align, const char *text) {
    char *dst = footer_left;
    if (!ui_theme()->card_frame || (text == NULL)) {
        return;
    }
    if (align == ALIGN_CENTER) {
        dst = footer_center;
    } else if (align == ALIGN_RIGHT) {
        dst = footer_right;
    }
    if (dst[0] != '\0') {
        strncat(dst, "\n", 191 - strlen(dst));
    }
    strncat(dst, text, 191 - strlen(dst));
}

static void footer_strip(char *text) {
    char *src = text;
    char *dst = text;
    while (*src) {
        if ((src[0] == '^') && src[1] && src[2]) {
            src += 3;
            continue;
        }
        *dst++ = *src;
        src++;
    }
    *dst = '\0';
}

static int footer_text_width(const char *text) {
    int nbytes = (int) strlen(text);
    rdpq_paragraph_t *layout;
    int width = 0;
    if (nbytes <= 0) {
        return 0;
    }
    layout = rdpq_paragraph_build(&(rdpq_textparms_t) { .wrap = WRAP_NONE }, FNT_DEFAULT, text, &nbytes);
    if (layout) {
        width = (int) layout->advance_x;
        rdpq_paragraph_free(layout);
    }
    return width;
}

static color_t footer_glyph_color(const char *label) {
    if ((label[0] == 'A') && ((label[1] == ':') || (label[1] == ' '))) {
        return RGBA32(0x30, 0xC0, 0x50, 0xFF);
    }
    if ((label[0] == 'B') && ((label[1] == ':') || (label[1] == ' '))) {
        return RGBA32(0xD0, 0x30, 0x30, 0xFF);
    }
    if ((label[0] == 'C') || (label[0] == 'R') || (strncmp(label, "L|Z", 3) == 0) || (label[0] == 'L')) {
        return ui_theme()->border;
    }
    return RGBA32(0x90, 0x90, 0x90, 0xFF);
}

static void footer_draw_item(int *x, int baseline, const char *label) {
    int glyph = 10;
    int width;
    if ((label == NULL) || (label[0] == '\0')) {
        return;
    }
    width = footer_text_width(label);
    rdpq_set_mode_fill(footer_glyph_color(label));
    rdpq_fill_rectangle(*x, baseline - 11, *x + glyph, baseline - 1);
    rdpq_text_print(NULL, FNT_DEFAULT, *x + glyph + 4, baseline, label);
    *x += glyph + 4 + width + 12;
}

static void footer_add_lines(char *dst, size_t dst_size, const char *src) {
    char copy[192];
    char *line;
    char *save = NULL;
    snprintf(copy, sizeof(copy), "%s", src ? src : "");
    line = strtok_r(copy, "\n", &save);
    while (line) {
        while (*line == ' ') {
            line++;
        }
        if (line[0] != '\0') {
            if (dst[0] != '\0') {
                strncat(dst, "|", dst_size - strlen(dst) - 1);
            }
            strncat(dst, line, dst_size - strlen(dst) - 1);
        }
        line = strtok_r(NULL, "\n", &save);
    }
}

void ui_theme_footer_flush(void) {
    char combined[384];
    char *token;
    char *save = NULL;
    int x = VISIBLE_AREA_X0 + 8;
    int baseline = LAYOUT_ACTIONS_SEPARATOR_Y + 22;
    int row = 0;
    int limit = VISIBLE_AREA_X1 - 8;

    if (!ui_theme()->card_frame) {
        footer_left[0] = footer_center[0] = footer_right[0] = '\0';
        footer_items[0] = footer_clock[0] = '\0';
        return;
    }

    combined[0] = '\0';
    if (footer_items[0] != '\0') {
        snprintf(combined, sizeof(combined), "%s", footer_items);
    } else {
        footer_strip(footer_left);
        footer_strip(footer_center);
        footer_strip(footer_right);
        footer_add_lines(combined, sizeof(combined), footer_left);
        footer_add_lines(combined, sizeof(combined), footer_center);
        footer_add_lines(combined, sizeof(combined), footer_right);
    }

    if (footer_clock[0] != '\0') {
        limit -= footer_text_width(footer_clock) + 16;
    }

    token = strtok_r(combined, "|", &save);
    while (token) {
        char item[72];
        int width;
        while (*token == ' ') {
            token++;
        }
        snprintf(item, sizeof(item), "%s", token);
        {
            size_t len = strlen(item);
            while ((len > 0) && (item[len - 1] == ' ')) {
                item[--len] = '\0';
            }
        }
        if (item[0] != '\0') {
            width = 10 + 4 + footer_text_width(item) + 12;
            if ((x + width > limit) && (row == 0)) {
                row = 1;
                x = VISIBLE_AREA_X0 + 8;
                baseline = LAYOUT_ACTIONS_SEPARATOR_Y + 40;
                limit = VISIBLE_AREA_X1 - 8;
            }
            footer_draw_item(&x, baseline, item);
        }
        token = strtok_r(NULL, "|", &save);
    }

    if (footer_clock[0] != '\0') {
        int width = footer_text_width(footer_clock);
        int clock_y = (row == 0) ? (LAYOUT_ACTIONS_SEPARATOR_Y + 22) : (LAYOUT_ACTIONS_SEPARATOR_Y + 40);
        rdpq_text_print(NULL, FNT_DEFAULT, VISIBLE_AREA_X1 - 8 - width, clock_y, footer_clock);
    }

    footer_left[0] = footer_center[0] = footer_right[0] = '\0';
    footer_items[0] = footer_clock[0] = '\0';
}

void ui_theme_draw_splash(void) {
    const ui_theme_t *theme = ui_theme();
    ui_theme_draw_background();
    if (lockup) {
        rdpq_mode_push();
        rdpq_set_mode_standard();
        rdpq_mode_alphacompare(1);
        rdpq_sprite_blit(lockup, DISPLAY_CENTER_X - (lockup->width / 2), DISPLAY_CENTER_Y - (lockup->height / 2), NULL);
        rdpq_mode_pop();
    } else {
        rdpq_text_print(
            &(rdpq_textparms_t) { .align = ALIGN_CENTER, .valign = VALIGN_CENTER, .width = DISPLAY_WIDTH, .height = 40 },
            FNT_DEFAULT,
            0,
            DISPLAY_CENTER_Y - 20,
            theme->name
        );
    }
}
