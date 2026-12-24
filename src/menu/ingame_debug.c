#include <libdragon.h>
#include <libcart/cart.h>
#include <stdio.h>

#include "ingame_debug.h"

bool expansion_pak_present(void) {
    volatile uint32_t *os_mem_size = (volatile uint32_t *) 0x80000318;
    volatile uint32_t *low = (volatile uint32_t *) 0xA03FFFF0;
    volatile uint32_t *high = (volatile uint32_t *) 0xA07FFFF0;
    uint32_t saved_low;
    uint32_t saved_high;
    bool expanded;

    if (is_memory_expanded() || (*os_mem_size >= 0x00800000u)) {
        return true;
    }

    /* 4 MiB RDRAM mirrors the upper window. Independent values mean 8 MiB. */
    saved_low = *low;
    saved_high = *high;
    *low = 0x12345678u;
    *high = 0xABCDEF01u;
    expanded = (*low == 0x12345678u) && (*high == 0xABCDEF01u);
    *high = saved_high;
    *low = saved_low;
    return expanded;
}

const char *ingame_feature_block_reason(menu_t *menu, bool setting_enabled) {
    if (!setting_enabled) {
        return "setting is off";
    }
    if (cart_type != CART_SC) {
        return "flashcart is not a SummerCart64";
    }
    if (!expansion_pak_present()) {
        return "Expansion Pak was not detected";
    }
    (void) menu;
    return NULL;
}

void ingame_debug_write(menu_t *menu, const char *feature, bool armed, const char *reason) {
    char path[64];
    FILE *file;
    uint32_t watch_before;
    uint32_t watch_after;

    if ((menu == NULL) || !menu->settings.igr_debug_enabled) {
        return;
    }

    snprintf(path, sizeof(path), "%smenu/ingame_debug.txt", menu->storage_prefix);
    file = fopen(path, "w");
    if (file == NULL) {
        return;
    }

    asm volatile ("mfc0 %0, $18" : "=r"(watch_before));
    asm volatile ("mtc0 %0, $18" :: "r"(0x00000181));
    asm volatile ("mfc0 %0, $18" : "=r"(watch_after));
    asm volatile ("mtc0 $zero, $18");

    fprintf(file, "feature=%s\n", feature);
    fprintf(file, "armed=%s\n", armed ? "yes" : "no");
    fprintf(file, "reason=%s\n", reason ? reason : "none");
    fprintf(file, "setting_igr=%s\n", menu->settings.igr_enabled ? "on" : "off");
    fprintf(file, "setting_panel=%s\n", menu->settings.panel_enabled ? "on" : "off");
    fprintf(file, "debug=%s\n", menu->settings.igr_debug_enabled ? "on" : "off");
    fprintf(file, "cart_type=%d\n", cart_type);
    fprintf(file, "memory_size=%d\n", get_memory_size());
    fprintf(file, "os_mem_size=0x%08lX\n", (unsigned long) (*(volatile uint32_t *) 0x80000318));
    fprintf(file, "expansion_present=%s\n", expansion_pak_present() ? "yes" : "no");
    fprintf(file, "watchlo_readback=0x%08lX\n", (unsigned long) watch_after);
    fprintf(file, "watchlo_before=0x%08lX\n", (unsigned long) watch_before);
    fprintf(file, "boot_igr=%s\n", (menu->boot_params && menu->boot_params->igr_enabled) ? "yes" : "no");
    fprintf(file, "boot_panel=%s\n", (menu->boot_params && menu->boot_params->panel_enabled) ? "yes" : "no");
    fclose(file);
}
