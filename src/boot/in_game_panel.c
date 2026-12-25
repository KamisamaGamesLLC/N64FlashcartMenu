/**
 * @file in_game_panel.c
 * @brief Copies the resident panel blob into Expansion Pak RAM.
 * @ingroup boot
 */

#include <libdragon.h>
#include <stdbool.h>
#include <stdint.h>

#include "boot_io.h"
#include "in_game_panel.h"

#define PANEL_MAGIC_ADDRESS 0x807DF000u
#define PANEL_OPEN_ADDRESS 0x807DF004u
#define PANEL_CHEATS_ADDRESS 0x807DF008u
#define PANEL_CHEATS_AVAILABLE_ADDRESS 0x807DF00Cu

extern const uint8_t in_game_panel_blob_start[] __attribute__((section(".data")));
extern const uint32_t in_game_panel_blob_size __attribute__((section(".data")));

bool in_game_panel_supported(void) {
    volatile uint32_t *os_mem_size = (volatile uint32_t *) 0x80000318;
    return is_memory_expanded() || (*os_mem_size >= 0x00800000u);
}

bool in_game_panel_install(bool cheats_available) {
    uint32_t size;
    io32_t *dst;

    if (!in_game_panel_supported()) {
        return false;
    }

    size = in_game_panel_blob_size;
    if ((size < 16u) || (size > 0x20000u)) {
        return false;
    }

    dst = (io32_t *) IN_GAME_PANEL_ADDRESS;
    for (uint32_t i = 0; i < (0x12000u / 4u); i++) {
        dst[i] = 0;
    }
    for (uint32_t i = 0; i < ((size + 3u) / 4u); i++) {
        dst[i] = ((const uint32_t *) in_game_panel_blob_start)[i];
    }

    *(volatile uint32_t *) PANEL_MAGIC_ADDRESS = IN_GAME_PANEL_MAGIC;
    *(volatile uint32_t *) PANEL_OPEN_ADDRESS = 0;
    *(volatile uint32_t *) PANEL_CHEATS_ADDRESS = 1;
    *(volatile uint32_t *) PANEL_CHEATS_AVAILABLE_ADDRESS = cheats_available ? 1u : 0u;

    data_cache_hit_writeback_invalidate((void *) IN_GAME_PANEL_ADDRESS, 0x10000u);
    inst_cache_hit_invalidate((void *) IN_GAME_PANEL_ADDRESS, 0x10000u);
    return true;
}
