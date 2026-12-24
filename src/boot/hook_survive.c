#include <libdragon.h>
#include <stdint.h>

#include "boot_io.h"
#include "hook_survive.h"

extern uint8_t hook_survive_start[];
extern uint8_t hook_survive_end[];
extern uint8_t hook_runtime_start[];

static uint32_t copied_runtime_address;

void hook_survive_install(uint32_t engine_address, bool debug_enabled) {
    uint32_t size = (uint32_t) (hook_survive_end - hook_survive_start);
    uint32_t runtime_offset = (uint32_t) (hook_runtime_start - hook_survive_start);
    io32_t *dst = (io32_t *) HOOK_SURVIVE_ADDRESS;
    volatile uint32_t *status = (volatile uint32_t *) HOOK_STATUS_ADDRESS;

    for (uint32_t i = 0; i < ((size + 3u) / 4u); i++) {
        dst[i] = ((uint32_t *) hook_survive_start)[i];
    }

    status[0] = engine_address;
    status[1] = 0;
    status[2] = 0;
    status[3] = 0;
    status[4] = 0;
    status[5] = 0;
    status[6] = debug_enabled ? 1u : 0u;
    status[7] = 0;

    copied_runtime_address = HOOK_SURVIVE_ADDRESS + runtime_offset;
    status[8] = copied_runtime_address;

    data_cache_hit_writeback_invalidate((void *) HOOK_SURVIVE_ADDRESS, size + 0x200);
    inst_cache_hit_invalidate((void *) HOOK_SURVIVE_ADDRESS, size);
}

uint32_t hook_survive_entry(void) {
    return HOOK_SURVIVE_ADDRESS;
}

uint32_t hook_runtime_entry(void) {
    return copied_runtime_address ? copied_runtime_address : HOOK_SURVIVE_ADDRESS;
}
