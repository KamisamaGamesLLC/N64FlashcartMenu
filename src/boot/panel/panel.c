/* Freestanding in-game panel. No libdragon, no libc. */

#include <stdint.h>

#define PANEL_COMBO 0x3030u /* L+R+Z+Start */
#define BTN_A 0x8000u
#define BTN_B 0x4000u
#define BTN_DU 0x0800u
#define BTN_DD 0x0400u

#define SI_DRAM 0xA4800000u
#define SI_READ 0xA4800004u
#define SI_WRITE 0xA4800010u
#define SI_STATUS 0xA4800018u
#define SI_BUSY 0x0003u
#define PIF_RAM 0xBFC007C0u

#define VI_CR 0xA4400000u
#define VI_ORIGIN 0xA4400004u
#define VI_WIDTH 0xA4400008u

extern uint32_t panel_open;
extern uint32_t panel_cheats_enabled;
extern uint32_t panel_cheats_available;

static uint16_t prev_buttons = 0;
static int selected = 0;
static int combo_latched = 0;

static volatile uint32_t *reg(uint32_t addr) {
    return (volatile uint32_t *) addr;
}

static uint16_t read_buttons_pif(void) {
    volatile uint16_t *buttons = (volatile uint16_t *) 0xBFC007C4u;
    return *buttons;
}

static int si_wait(void) {
    for (int i = 0; i < 100000; i++) {
        if ((*reg(SI_STATUS) & SI_BUSY) == 0) {
            return 1;
        }
    }
    return 0;
}

static uint16_t poll_controller(void) {
    static uint8_t block[64] __attribute__((aligned(8))) = {0};
    volatile uint8_t *cmd = (volatile uint8_t *) (0xA0000000u | ((uint32_t) block & 0x1FFFFFFFu));
    uint16_t fallback = read_buttons_pif();

    if (!si_wait()) {
        return fallback;
    }

    for (int i = 0; i < 64; i++) {
        cmd[i] = 0;
    }
    cmd[0] = 0xFF;
    cmd[1] = 0x01;
    cmd[2] = 0x04;
    cmd[3] = 0x01;
    cmd[4] = 0xFF;
    cmd[5] = 0xFF;
    cmd[6] = 0xFF;
    cmd[7] = 0xFF;
    cmd[8] = 0xFE;

    *reg(SI_DRAM) = (uint32_t) block & 0x1FFFFFFFu;
    *reg(SI_WRITE) = 0x1FC007C0u;
    if (!si_wait()) {
        return fallback;
    }

    *reg(SI_DRAM) = (uint32_t) block & 0x1FFFFFFFu;
    *reg(SI_READ) = 0x1FC007C0u;
    if (!si_wait()) {
        return fallback;
    }

    return (uint16_t) ((cmd[4] << 8) | cmd[5]);
}

static void plot(uint32_t origin, uint32_t width, uint32_t bpp, int x, int y, uint32_t color) {
    if ((x < 0) || (y < 0) || ((uint32_t) x >= width) || (y >= 240)) {
        return;
    }
    uint32_t addr = 0xA0000000u | (origin & 0x00FFFFFFu);
    if (bpp == 4) {
        volatile uint32_t *fb = (volatile uint32_t *) addr;
        fb[y * width + x] = color;
    } else {
        volatile uint16_t *fb = (volatile uint16_t *) addr;
        fb[y * width + x] = (uint16_t) color;
    }
}

static void fill_rect(uint32_t origin, uint32_t width, uint32_t bpp, int x, int y, int w, int h, uint32_t color) {
    for (int row = 0; row < h; row++) {
        for (int col = 0; col < w; col++) {
            plot(origin, width, bpp, x + col, y + row, color);
        }
    }
}

/* 5x7 glyphs for the characters the panel actually draws. */
static const uint8_t *glyph(char ch) {
    static const uint8_t blank[7] = {0, 0, 0, 0, 0, 0, 0};
    static const uint8_t letters[][7] = {
        ['A' - 'A'] = {0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11},
        ['C' - 'A'] = {0x0E, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0E},
        ['E' - 'A'] = {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F},
        ['G' - 'A'] = {0x0E, 0x11, 0x10, 0x17, 0x11, 0x11, 0x0E},
        ['H' - 'A'] = {0x11, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11},
        ['I' - 'A'] = {0x0E, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E},
        ['M' - 'A'] = {0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11},
        ['N' - 'A'] = {0x11, 0x19, 0x15, 0x13, 0x11, 0x11, 0x11},
        ['O' - 'A'] = {0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E},
        ['R' - 'A'] = {0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11},
        ['S' - 'A'] = {0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E},
        ['T' - 'A'] = {0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04},
        ['U' - 'A'] = {0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E},
        ['X' - 'A'] = {0x11, 0x11, 0x0A, 0x04, 0x0A, 0x11, 0x11},
    };
    if ((ch >= 'A') && (ch <= 'X')) {
        return letters[ch - 'A'];
    }
    return blank;
}

static void draw_text(uint32_t origin, uint32_t width, uint32_t bpp, int x, int y, const char *text, uint32_t color) {
    for (int i = 0; text[i] != '\0'; i++) {
        const uint8_t *g = glyph(text[i]);
        for (int row = 0; row < 7; row++) {
            for (int col = 0; col < 5; col++) {
                if (g[row] & (1u << (4 - col))) {
                    plot(origin, width, bpp, x + i * 6 + col, y + row, color);
                }
            }
        }
    }
}

static void draw_panel(void) {
    uint32_t cr = *reg(VI_CR);
    uint32_t origin = *reg(VI_ORIGIN);
    uint32_t width = *reg(VI_WIDTH);
    uint32_t type = cr & 3u;
    uint32_t bpp = (type == 3u) ? 4u : 2u;
    uint32_t bg = (bpp == 4u) ? 0x141010FFu : 0x1085u;
    uint32_t fg = (bpp == 4u) ? 0xFFFFFFFFu : 0xFFFFu;
    uint32_t hi = (bpp == 4u) ? 0xE5533DFFu : 0xE28Fu;

    if ((origin == 0) || (width < 160) || (width > 640) || ((type != 2u) && (type != 3u))) {
        return;
    }

    fill_rect(origin, width, bpp, 36, 40, 248, 112, bg);
    fill_rect(origin, width, bpp, 36, 40, 248, 2, hi);
    fill_rect(origin, width, bpp, 36, 150, 248, 2, hi);

    {
        volatile uint32_t *art = (volatile uint32_t *) 0xA07E2000u;
        if (art[0] == 0x41525431u) {
            int art_w = (int) art[1];
            int art_h = (int) art[2];
            volatile uint16_t *pixels = (volatile uint16_t *) 0xA07E2010u;
            if ((art_w > 0) && (art_h > 0) && (art_w <= 80) && (art_h <= 112)) {
                for (int y = 0; y < art_h; y++) {
                    for (int x = 0; x < art_w; x++) {
                        uint16_t pixel = pixels[y * art_w + x];
                        uint32_t color = pixel;
                        if (bpp == 4u) {
                            uint32_t r = ((pixel >> 11) & 31u) * 255u / 31u;
                            uint32_t g = ((pixel >> 6) & 31u) * 255u / 31u;
                            uint32_t b = ((pixel >> 1) & 31u) * 255u / 31u;
                            color = (r << 24) | (g << 16) | (b << 8) | 0xFFu;
                        }
                        plot(origin, width, bpp, 44 + x, 52 + y, color);
                    }
                }
                fill_rect(origin, width, bpp, 42, 50, art_w + 4, 2, hi);
                fill_rect(origin, width, bpp, 42, 52 + art_h, art_w + 4, 2, hi);
                fill_rect(origin, width, bpp, 42, 50, 2, art_h + 4, hi);
                fill_rect(origin, width, bpp, 44 + art_w, 50, 2, art_h + 4, hi);
            }
        }
    }

    draw_text(origin, width, bpp, 120, 58, "RESUME", selected == 0 ? hi : fg);
    if (panel_cheats_available) {
        draw_text(origin, width, bpp, 120, 78, panel_cheats_enabled ? "CHEATS ON" : "CHEATS OFF", selected == 1 ? hi : fg);
        draw_text(origin, width, bpp, 120, 98, "EXIT", selected == 2 ? hi : fg);
    } else {
        draw_text(origin, width, bpp, 120, 78, "EXIT", selected == 1 ? hi : fg);
    }
}

static int item_count(void) {
    return panel_cheats_available ? 3 : 2;
}

int panel_tick(void) {
    panel_open = 1;
    selected = 0;
    combo_latched = 1;
    prev_buttons = read_buttons_pif();

    while (1) {
        uint16_t buttons = poll_controller();
        uint16_t pressed = (uint16_t) (buttons & ~prev_buttons);
        prev_buttons = buttons;

        if ((buttons & PANEL_COMBO) != PANEL_COMBO) {
            combo_latched = 0;
        }

        if (pressed & BTN_DD) {
            selected++;
            if (selected >= item_count()) {
                selected = 0;
            }
        } else if (pressed & BTN_DU) {
            selected--;
            if (selected < 0) {
                selected = item_count() - 1;
            }
        } else if (pressed & BTN_B) {
            panel_open = 0;
            return 1;
        } else if (pressed & BTN_A) {
            if (selected == 0) {
                panel_open = 0;
                return 1;
            }
            if (panel_cheats_available && (selected == 1)) {
                panel_cheats_enabled = panel_cheats_enabled ? 0 : 1;
            } else {
                panel_open = 0;
                return 2;
            }
        }

        draw_panel();
        (void) combo_latched;
    }
}
