#include <stdio.h>
#include <rdk.h>

#include "fonts.h"
#include "utils/fs.h"


static void load_default_font (char *custom_font_path) {
    char *font_path = "rom:/menu/fonts/Firple-Bold.font64";

    if (custom_font_path != NULL && strlen(custom_font_path) > 0) {
        // Only check file_exists if custom_font_path is a valid filesystem path (not rom:/)
        if (strncmp(custom_font_path, "rom:/", 5) != 0 && file_exists(custom_font_path)) {
            font_path = custom_font_path;
        }
    }

    rdpq_font_t *default_font = rdpq_font_load(font_path);

    rdpq_font_style(default_font, STL_DEFAULT, &((rdpq_fontstyle_t) { .color = RGBA32(0xFF, 0xFF, 0xFF, 0xFF) }));
    rdpq_font_style(default_font, STL_GREEN, &((rdpq_fontstyle_t) { .color = RGBA32(0x70, 0xFF, 0x70, 0xFF) }));
    rdpq_font_style(default_font, STL_BLUE, &((rdpq_fontstyle_t) { .color = RGBA32(0x70, 0xBC, 0xFF, 0xFF) }));
    rdpq_font_style(default_font, STL_YELLOW, &((rdpq_fontstyle_t) { .color = RGBA32(0xFF, 0xFF, 0x70, 0xFF) }));
    rdpq_font_style(default_font, STL_ORANGE, &((rdpq_fontstyle_t) { .color = RGBA32(0xFF, 0x99, 0x00, 0xFF) }));
    rdpq_font_style(default_font, STL_RED, &((rdpq_fontstyle_t) { .color = RGBA32(0xFF, 0x40, 0x40, 0xFF) }));
    rdpq_font_style(default_font, STL_GRAY, &((rdpq_fontstyle_t) { .color = RGBA32(0xA0, 0xA0, 0xA0, 0xFF) }));

    rdpq_text_register_font(FNT_DEFAULT, default_font);

    FILE *heading_file = fopen("rom:/menu/fonts/Cinzel-Regular.font64", "rb");
    if (heading_file) {
        fclose(heading_file);
        rdpq_font_t *heading = rdpq_font_load("rom:/menu/fonts/Cinzel-Regular.font64");
        if (heading) {
            rdpq_font_style(heading, STL_DEFAULT, &((rdpq_fontstyle_t) { .color = RGBA32(0xE0, 0xB0, 0x60, 0xFF) }));
            rdpq_text_register_font(FNT_HEADING, heading);
        }
    }
    heading_file = fopen("rom:/menu/fonts/Cinzel-Card.font64", "rb");
    if (heading_file) {
        fclose(heading_file);
        rdpq_font_t *card = rdpq_font_load("rom:/menu/fonts/Cinzel-Card.font64");
        if (card) {
            rdpq_font_style(card, STL_DEFAULT, &((rdpq_fontstyle_t) { .color = RGBA32(0xFF, 0xFF, 0xFF, 0xFF) }));
            rdpq_text_register_font(FNT_CARD, card);
        }
    }
    heading_file = fopen("rom:/menu/fonts/Cinzel-Small.font64", "rb");
    if (heading_file) {
        fclose(heading_file);
        rdpq_font_t *small = rdpq_font_load("rom:/menu/fonts/Cinzel-Small.font64");
        if (small) {
            rdpq_font_style(small, STL_DEFAULT, &((rdpq_fontstyle_t) { .color = RGBA32(0xFF, 0xFF, 0xFF, 0xFF) }));
            rdpq_text_register_font(FNT_CARD_SMALL, small);
        }
    }
}


void fonts_init (char *custom_font_path) {
    load_default_font(custom_font_path);
}
