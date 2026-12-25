#ifndef HOOK_SURVIVE_H__
#define HOOK_SURVIVE_H__

#include <stdbool.h>
#include <stdint.h>

#define HOOK_SURVIVE_ADDRESS 0x807C4000u
#define HOOK_STATUS_ADDRESS 0x807C4F00u
#define HOOK_RUNTIME_POINTER_ADDRESS 0x807C4F20u

void hook_survive_install(uint32_t engine_address, bool debug_enabled);
uint32_t hook_survive_entry(void);
uint32_t hook_runtime_entry(void);

#endif
