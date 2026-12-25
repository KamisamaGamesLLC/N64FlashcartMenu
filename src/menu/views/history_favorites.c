#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../bookkeeping.h"
#include "../fonts.h"
#include "../ui_components/constants.h"
#include "../ui_components/card_preview.h"
#include "../ui_theme.h"
#include "../sound.h"
#include "views.h"


typedef enum {
    BOOKKEEPING_TAB_CONTEXT_HISTORY,
    BOOKKEEPING_TAB_CONTEXT_FAVORITE,
    BOOKKEEPING_TAB_CONTEXT_NONE
} bookkeeping_tab_context_t;

/** Two text lines per entry, matching the original history/favorites layout. */
#define BOOKKEEPING_VISIBLE_ENTRIES     (LIST_ENTRIES / 2)
#define BOOKKEEPING_ENTRY_LINE_HEIGHT   (19)
#define BOOKKEEPING_ENTRY_HEIGHT        (BOOKKEEPING_ENTRY_LINE_HEIGHT * 2)
#define BOOKKEEPING_FAST_SCROLL_STEP    (10)
#define BOOKKEEPING_LIST_BUFFER_SIZE    (4096)
#define BOOKKEEPING_ROW_TEXT_MAX        (192)


static bookkeeping_tab_context_t tab_context = BOOKKEEPING_TAB_CONTEXT_NONE;
static int selected_item = -1;
static bookkeeping_item_t *item_list;
static uint16_t item_max = 0;
static int item_count = 0;


static int item_count_used(void) {
    int used = 0;

    if ((item_list == NULL) || (item_max == 0)) {
        return 0;
    }

    for (uint16_t i = 0; i < item_max; i++) {
        if (item_list[i].bookkeeping_type != BOOKKEEPING_TYPE_EMPTY) {
            used++;
        } else {
            break;
        }
    }

    return used;
}

static void item_reset_selected(menu_t *menu) {
    (void) menu;

    item_count = item_count_used();
    selected_item = -1;

    if (item_count > 0) {
        selected_item = 0;
    }
}

static void item_clamp_selected(void) {
    item_count = item_count_used();

    if (item_count <= 0) {
        selected_item = -1;
        return;
    }

    if (selected_item < 0) {
        selected_item = 0;
    } else if (selected_item >= item_count) {
        selected_item = item_count - 1;
    }
}

static void item_move(int delta) {
    int last;
    int step;
    int remaining;

    if ((selected_item < 0) || (item_count <= 0) || (delta == 0)) {
        return;
    }

    last = selected_item;
    step = (delta > 0) ? 1 : -1;
    remaining = (delta > 0) ? delta : -delta;

    while (remaining-- > 0) {
        int next = selected_item + step;

        if ((next < 0) || (next >= item_count)) {
            break;
        }

        if ((item_list == NULL) || (next >= item_max) ||
            (item_list[next].bookkeeping_type == BOOKKEEPING_TYPE_EMPTY)) {
            break;
        }

        selected_item = next;
    }

    if (selected_item != last) {
        sound_play_effect(SFX_CURSOR);
    }
}

static int list_starting_position(void) {
    int starting_position = 0;

    if ((item_count > BOOKKEEPING_VISIBLE_ENTRIES) &&
        (selected_item >= (BOOKKEEPING_VISIBLE_ENTRIES / 2))) {
        starting_position = selected_item - (BOOKKEEPING_VISIBLE_ENTRIES / 2);
        if (starting_position > (item_count - BOOKKEEPING_VISIBLE_ENTRIES)) {
            starting_position = item_count - BOOKKEEPING_VISIBLE_ENTRIES;
        }
        if (starting_position < 0) {
            starting_position = 0;
        }
    }

    return starting_position;
}

static void append_list_text(char *buffer, size_t buffer_size, const char *fmt, ...) {
    size_t used;
    va_list args;
    int written;

    if ((buffer == NULL) || (buffer_size == 0) || (fmt == NULL)) {
        return;
    }

    used = strnlen(buffer, buffer_size);
    if (used >= (buffer_size - 1)) {
        return;
    }

    va_start(args, fmt);
    written = vsnprintf(buffer + used, buffer_size - used, fmt, args);
    va_end(args);

    if (written < 0) {
        buffer[used] = '\0';
    }
}

static void process(menu_t *menu) {
    int step = menu->actions.go_fast ? BOOKKEEPING_FAST_SCROLL_STEP : 1;

    item_clamp_selected();

    if(menu->actions.go_down) {
        item_move(step);
    } else if(menu->actions.go_up) {
        item_move(-step);
    } else if(menu->actions.enter && selected_item != -1 &&
              selected_item < item_max && item_list != NULL) {
                
        if(tab_context == BOOKKEEPING_TAB_CONTEXT_FAVORITE) {
            menu->load.load_favorite_id = selected_item;
            menu->load.load_history_id = -1;
        } else if(tab_context == BOOKKEEPING_TAB_CONTEXT_HISTORY) {
            menu->load.load_history_id = selected_item;
            menu->load.load_favorite_id = -1;
        }           

        if(item_list[selected_item].bookkeeping_type == BOOKKEEPING_TYPE_DISK) {
            menu->next_mode = MENU_MODE_LOAD_DISK;
            sound_play_effect(SFX_ENTER);
        } else if(item_list[selected_item].bookkeeping_type == BOOKKEEPING_TYPE_PATCH) {
            menu->next_mode = MENU_MODE_LOAD_ROM_PATCH;
            sound_play_effect(SFX_ENTER);
        } else if(item_list[selected_item].bookkeeping_type == BOOKKEEPING_TYPE_ROM) {
            if (menu->load.rom_patch_selecting_rom) {
                rom_info_free_meta(&menu->load.rom_info);
                path_free(menu->load.rom_path);
                menu->load.rom_path = path_clone(item_list[selected_item].primary_path);
                menu->load.load_history_id = -1;
                menu->load.load_favorite_id = -1;
                menu->load.rom_patch_selecting_rom = false;
                menu->load.rom_patch_rom_selected = true;
                menu->next_mode = MENU_MODE_LOAD_ROM_PATCH;
            } else {
                menu->next_mode = MENU_MODE_LOAD_ROM;
            }
            sound_play_effect(SFX_ENTER);
        }
    } else if (menu->actions.go_left) {
        if(tab_context == BOOKKEEPING_TAB_CONTEXT_FAVORITE) {
            menu->next_mode = MENU_MODE_HISTORY;
        } else if(tab_context == BOOKKEEPING_TAB_CONTEXT_HISTORY) {
            menu->next_mode = MENU_MODE_BROWSER;
        }
        sound_play_effect(SFX_CURSOR);       
    } else if (menu->actions.go_right) {
        if(tab_context == BOOKKEEPING_TAB_CONTEXT_FAVORITE) {
            menu->next_mode = MENU_MODE_BROWSER;
        } else if(tab_context == BOOKKEEPING_TAB_CONTEXT_HISTORY) {
            menu->next_mode = MENU_MODE_FAVORITE;
        }
        sound_play_effect(SFX_CURSOR);
    }else if(tab_context == BOOKKEEPING_TAB_CONTEXT_FAVORITE && menu->actions.options && selected_item != -1) {
        bookkeeping_favorite_remove(&menu->bookkeeping, selected_item);
        item_clamp_selected();
        sound_play_effect(SFX_SETTING);
    }
}

static void draw_list(menu_t *menu, surface_t *display) {
    int starting_position;
    int visible_entries;
    int highlight_y;
    char buffer[BOOKKEEPING_LIST_BUFFER_SIZE];
    int nbytes;

    (void) menu;
    (void) display;

    item_count = item_count_used();

    if (item_count <= 0) {
        ui_components_main_text_draw(
            STL_DEFAULT,
            ALIGN_LEFT, VALIGN_TOP,
            "\n"
            "^%02X%s",
            STL_GRAY,
            (tab_context == BOOKKEEPING_TAB_CONTEXT_FAVORITE)
                ? "** no favorites **"
                : "** no recently played games **"
        );
        return;
    }

    if (selected_item < 0) {
        selected_item = 0;
    }

    starting_position = list_starting_position();
    visible_entries = item_count - starting_position;
    if (visible_entries > BOOKKEEPING_VISIBLE_ENTRIES) {
        visible_entries = BOOKKEEPING_VISIBLE_ENTRIES;
    }

    {
        int list_x0 = VISIBLE_AREA_X0;
        int list_y0 = VISIBLE_AREA_Y0 + ui_theme_header_height() + TEXT_MARGIN_VERTICAL + TAB_HEIGHT;
        int list_x1 = VISIBLE_AREA_X1;
        int list_y1 = LAYOUT_ACTIONS_SEPARATOR_Y;
        int text_x = VISIBLE_AREA_X0 + TEXT_MARGIN_HORIZONTAL;
        int text_w = VISIBLE_AREA_WIDTH - LIST_SCROLLBAR_WIDTH - (TEXT_MARGIN_HORIZONTAL * 2);
        if (card_preview_active()) {
            ui_theme_list_rect(&list_x0, &list_y0, &list_x1, &list_y1);
            text_x = list_x0 + TEXT_MARGIN_HORIZONTAL;
            text_w = (list_x1 - list_x0) - LIST_SCROLLBAR_WIDTH - (TEXT_MARGIN_HORIZONTAL * 2);
        } else {
            ui_components_list_scrollbar_draw(selected_item, item_count, BOOKKEEPING_VISIBLE_ENTRIES);
        }

        if ((selected_item >= starting_position) &&
            (selected_item < (starting_position + visible_entries))) {
            highlight_y = list_y0 + TEXT_OFFSET_VERTICAL +
                          ((selected_item - starting_position) * BOOKKEEPING_ENTRY_HEIGHT);

            ui_components_box_draw(
                list_x0,
                highlight_y,
                list_x1 - (card_preview_active() ? 0 : LIST_SCROLLBAR_WIDTH),
                highlight_y + (BOOKKEEPING_ENTRY_HEIGHT + 1),
                FILE_LIST_HIGHLIGHT_COLOR
            );
            if (card_preview_active()) {
                ui_components_box_draw(list_x0, highlight_y, list_x0 + 4, highlight_y + BOOKKEEPING_ENTRY_HEIGHT + 1, ui_theme()->border);
            }
        }

        buffer[0] = 0;

        for (int i = 0; i < visible_entries; i++) {
            int index = starting_position + i;
            const char *primary_name = "";
            const char *secondary_name = "";

            if ((index < 0) || (index >= item_max) || (item_list == NULL)) {
                break;
            }

            if (path_has_value(item_list[index].primary_path)) {
                primary_name = path_last_get(item_list[index].primary_path);
                if (primary_name == NULL) {
                    primary_name = "";
                }
            }

            append_list_text(
                buffer,
                sizeof(buffer),
                "%d  : %.*s\n",
                index + 1,
                BOOKKEEPING_ROW_TEXT_MAX,
                primary_name
            );

            if (path_has_value(item_list[index].secondary_path)) {
                secondary_name = path_last_get(item_list[index].secondary_path);
                if (secondary_name == NULL) {
                    secondary_name = "";
                }
                append_list_text(
                    buffer,
                    sizeof(buffer),
                    "     %.*s\n",
                    BOOKKEEPING_ROW_TEXT_MAX,
                    secondary_name
                );
            } else {
                append_list_text(buffer, sizeof(buffer), "\n");
            }
        }

        nbytes = (int) strnlen(buffer, sizeof(buffer));
        rdpq_set_scissor(list_x0, list_y0, list_x1, list_y1);
        rdpq_text_printn(
            &(rdpq_textparms_t) {
                .width = text_w,
                .height = list_y1 - list_y0 - (TEXT_MARGIN_VERTICAL * 2),
                .align = ALIGN_LEFT,
                .valign = VALIGN_TOP,
                .wrap = WRAP_ELLIPSES,
                .line_spacing = TEXT_OFFSET_VERTICAL,
            },
            FNT_DEFAULT,
            text_x,
            list_y0 + TEXT_OFFSET_VERTICAL,
            buffer,
            nbytes
        );
        rdpq_set_scissor(0, 0, DISPLAY_WIDTH, DISPLAY_HEIGHT);
    }
}

static void draw(menu_t *menu, surface_t *display) {
    rdpq_attach(display, NULL);

    ui_components_background_draw();

    ui_theme_set_header_label("COLLECTION");
    ui_theme_set_browser_split(card_preview_active());

    if(tab_context == BOOKKEEPING_TAB_CONTEXT_FAVORITE) {
        ui_components_tabs_common_draw(2);
    } else if(tab_context == BOOKKEEPING_TAB_CONTEXT_HISTORY) {
        ui_components_tabs_common_draw(1);
    }

    ui_components_layout_draw_tabbed();

    draw_list(menu, display);

    if (card_preview_active() && (selected_item >= 0) && item_list && (selected_item < item_max) &&
        path_has_value(item_list[selected_item].primary_path)) {
        card_preview_item_t item = {
            .name = path_last_get(item_list[selected_item].primary_path),
            .type = ENTRY_TYPE_ROM,
            .rom_path = path_get(item_list[selected_item].primary_path),
            .favorite = (tab_context == BOOKKEEPING_TAB_CONTEXT_FAVORITE),
        };
        card_preview_draw(menu, &item);
    }
    ui_theme_set_browser_split(false);

    if(selected_item != -1) {
        ui_components_actions_bar_text_draw(
            STL_DEFAULT,
            ALIGN_LEFT, VALIGN_TOP,
            "A: Load Game\n"
            "\n"
        );
        
        if(tab_context == BOOKKEEPING_TAB_CONTEXT_FAVORITE && selected_item != -1) {
            ui_components_actions_bar_text_draw(
                STL_DEFAULT,
                ALIGN_RIGHT, VALIGN_TOP,
                "R: Remove item\n"
                "\n"
            );
        }
    }

    if (ui_theme()->card_frame) {
        char clock[32] = "";
        if (menu->current_time >= 0) {
            snprintf(clock, sizeof(clock), "%s", ctime(&menu->current_time));
            clock[strcspn(clock, "\n")] = '\0';
        }
        ui_theme_footer_set(
            (tab_context == BOOKKEEPING_TAB_CONTEXT_FAVORITE)
                ? "A Load|B Back|C Fast scroll|Tabs|R Remove"
                : "A Load|B Back|C Fast scroll|Tabs",
            clock
        );
    } else {
        ui_components_actions_bar_text_draw(
            STL_DEFAULT,
            ALIGN_CENTER, VALIGN_TOP,
            "▼/▲ Scroll | ◀ Tabs ▶\n"
            "%s",
            ctime(&menu->current_time)
        );
    }    

    ui_components_show();   
}

void view_favorite_init (menu_t *menu) {
    tab_context = BOOKKEEPING_TAB_CONTEXT_FAVORITE;
    item_list = menu->bookkeeping.favorite_items;
    item_max = FAVORITES_COUNT;

    item_reset_selected(menu);
}

void view_favorite_display (menu_t *menu, surface_t *display) {
    process(menu);
    draw(menu, display); 
}

void view_history_init (menu_t *menu) {
    tab_context = BOOKKEEPING_TAB_CONTEXT_HISTORY;
    item_list = menu->bookkeeping.history_items;
    item_max = HISTORY_COUNT;

    item_reset_selected(menu);
}

void view_history_display (menu_t *menu, surface_t *display) {
    process(menu);
    draw(menu, display); 
}
