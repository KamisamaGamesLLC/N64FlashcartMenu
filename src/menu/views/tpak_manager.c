#include <stdio.h>
#include <string.h>
#include <libdragon.h>

#include "../sound.h"
#include "../tpak_save.h"
#include "views.h"

static const char *controller_tabs[] = {
    "Controller 1",
    "Controller 2",
    "Controller 3",
    "Controller 4",
};

static int controller_selected;
static tpak_cart_info_t cart_info;
static bool show_backup_confirm;
static bool show_restore_confirm;
static bool show_result;
static char result_message[128];

static void refresh_cart(void) {
    memset(&cart_info, 0, sizeof(cart_info));
    tpak_probe_cartridge(controller_selected, &cart_info);
}

static void process(menu_t *menu) {
    if (show_result) {
        if (menu->actions.enter || menu->actions.back) {
            show_result = false;
            refresh_cart();
            sound_play_effect(SFX_ENTER);
        }
        return;
    }

    if (show_backup_confirm) {
        if (menu->actions.enter) {
            char error[96] = {0};
            show_backup_confirm = false;
            if (tpak_backup_save(controller_selected, &cart_info, error, sizeof(error))) {
                snprintf(result_message, sizeof(result_message), "Save backed up to SD.");
            } else {
                snprintf(result_message, sizeof(result_message), "%s", error);
            }
            show_result = true;
            sound_play_effect(SFX_SETTING);
        } else if (menu->actions.back) {
            show_backup_confirm = false;
            sound_play_effect(SFX_EXIT);
        }
        return;
    }

    if (show_restore_confirm) {
        if (menu->actions.enter) {
            char error[96] = {0};
            show_restore_confirm = false;
            if (tpak_restore_save(controller_selected, &cart_info, error, sizeof(error))) {
                snprintf(result_message, sizeof(result_message), "Save restored and verified.");
            } else {
                snprintf(result_message, sizeof(result_message), "%s", error);
            }
            show_result = true;
            sound_play_effect(SFX_SETTING);
        } else if (menu->actions.back) {
            show_restore_confirm = false;
            sound_play_effect(SFX_EXIT);
        }
        return;
    }

    if (menu->actions.go_left) {
        controller_selected = (controller_selected + 3) % 4;
        refresh_cart();
        sound_play_effect(SFX_CURSOR);
    } else if (menu->actions.go_right) {
        controller_selected = (controller_selected + 1) % 4;
        refresh_cart();
        sound_play_effect(SFX_CURSOR);
    } else if (menu->actions.enter && cart_info.battery_save) {
        show_backup_confirm = true;
        sound_play_effect(SFX_SETTING);
    } else if (menu->actions.options && cart_info.battery_save) {
        show_restore_confirm = true;
        sound_play_effect(SFX_SETTING);
    } else if (menu->actions.back) {
        menu->next_mode = MENU_MODE_BROWSER;
        sound_play_effect(SFX_EXIT);
    } else if (menu->actions.lz_context) {
        refresh_cart();
        sound_play_effect(SFX_SETTING);
    }
}

static void draw(menu_t *menu, surface_t *display) {
    char save_path[TPAK_SAVE_PATH_MAX];

    (void) menu;
    rdpq_attach(display, NULL);
    ui_components_background_draw();
    ui_components_tabs_draw(controller_tabs, 4, controller_selected, 132.0f);
    ui_components_layout_draw_tabbed();

    if (!cart_info.transfer_pak_present) {
        ui_components_main_text_draw(
            STL_DEFAULT, ALIGN_LEFT, VALIGN_TOP,
            "\nNo Transfer Pak in this controller.\n"
        );
    } else if (!cart_info.cartridge_present || !cart_info.header_valid) {
        ui_components_main_text_draw(
            STL_DEFAULT, ALIGN_LEFT, VALIGN_TOP,
            "\n%s\n",
            cart_info.error[0] ? cart_info.error : "No Game Boy cartridge detected."
        );
    } else {
        tpak_build_save_path(cart_info.title, save_path, sizeof(save_path));
        ui_components_main_text_draw(
            STL_DEFAULT, ALIGN_LEFT, VALIGN_TOP,
            "\n"
            "Title: %s\n"
            "Cartridge type: %02X\n"
            "Save RAM: %lu bytes\n"
            "Battery save: %s\n"
            "SD file: %s\n",
            cart_info.title[0] ? cart_info.title : "(no title)",
            cart_info.cartridge_type,
            (unsigned long) cart_info.ram_bytes,
            cart_info.battery_save ? "Yes" : "No",
            save_path
        );
    }

    ui_components_actions_bar_text_draw(
        STL_DEFAULT, ALIGN_LEFT, VALIGN_TOP,
        "A: Backup save\n"
        "B: Exit"
    );
    ui_components_actions_bar_text_draw(
        STL_DEFAULT, ALIGN_RIGHT, VALIGN_TOP,
        "R: Restore save\n"
        "L|Z: Refresh"
    );
    ui_components_actions_bar_text_draw(
        STL_DEFAULT, ALIGN_CENTER, VALIGN_TOP,
        "◀ Controller ▶\n"
    );

    if (show_backup_confirm) {
        ui_components_messagebox_draw(
            "Back up this Game Boy save to SD?\n\n"
            "A: Yes        B: No"
        );
    } else if (show_restore_confirm) {
        ui_components_messagebox_draw(
            "Restore the SD save onto this cartridge?\n"
            "This overwrites the cartridge save.\n\n"
            "A: Yes        B: No"
        );
    } else if (show_result) {
        ui_components_messagebox_draw(
            "%s\n\n"
            "Press A to continue.",
            result_message
        );
    }

    rdpq_detach_show();
}

void view_tpak_manager_init(menu_t *menu) {
    (void) menu;
    controller_selected = 0;
    show_backup_confirm = false;
    show_restore_confirm = false;
    show_result = false;
    result_message[0] = '\0';
    refresh_cart();
}

void view_tpak_manager_display(menu_t *menu, surface_t *display) {
    process(menu);
    draw(menu, display);
}
