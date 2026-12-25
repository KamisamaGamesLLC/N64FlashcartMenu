#ifndef UI_THEME_H__
#define UI_THEME_H__

#include <rdk.h>
#include <stdbool.h>

typedef enum {
    UI_THEME_ORIGINAL = 0,
    UI_THEME_KAMISAMA = 1,
    UI_THEME_KAMISAMA_CARD = 2,
    UI_THEME_COUNT
} ui_theme_id_t;

typedef struct {
    const char *name;
    color_t background;
    color_t background_bottom;
    color_t glow;
    color_t panel;
    color_t border;
    color_t text;
    color_t selection;
    color_t progress_bg;
    color_t progress_fill;
    color_t scrollbar_bg;
    color_t scrollbar_inactive;
    color_t scrollbar_thumb;
    color_t dialog;
    color_t tab_active_bg;
    color_t tab_inactive_bg;
    color_t tab_active_border;
    color_t tab_inactive_border;
    color_t footer;
    const char *emblem_path;
    const char *lockup_path;
    bool gradient;
    bool header;
    bool footer_bar;
    bool card_frame;
    int header_height;
} ui_theme_t;

void ui_theme_init(void);
void ui_theme_set(ui_theme_id_t id);
ui_theme_id_t ui_theme_get(void);
const ui_theme_t *ui_theme(void);
sprite_t *ui_theme_emblem(void);
const char *ui_theme_name(ui_theme_id_t id);
int ui_theme_header_height(void);
void ui_theme_draw_background(void);
void ui_theme_draw_header(void);
void ui_theme_draw_footer(void);
void ui_theme_footer_note(int align, const char *text);
void ui_theme_footer_set(const char *items, const char *clock);
void ui_theme_footer_flush(void);
void ui_theme_draw_splash(void);
void ui_theme_draw_art_frame(int x, int y, int width, int height);
void ui_theme_draw_list_panel(void);
void ui_theme_list_rect(int *x0, int *y0, int *x1, int *y1);
void ui_theme_preview_rect(int *x0, int *y0, int *x1, int *y1);
void ui_theme_set_browser_split(bool enabled);
void ui_theme_set_header_label(const char *label);
int ui_theme_list_visible_rows(void);

#endif
