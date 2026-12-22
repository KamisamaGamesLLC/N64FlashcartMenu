/**
 * @file tpak_save.h
 * @brief Transfer Pak Game Boy cartridge save helpers.
 * @ingroup menu
 */

#ifndef TPAK_SAVE_H__
#define TPAK_SAVE_H__

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <libdragon.h>

#define TPAK_SAVE_DIR "sd:/tpak_saves"
#define TPAK_TITLE_MAX 17
#define TPAK_SAVE_PATH_MAX 96
#define TPAK_RAM_MAX_BYTES (128 * 1024)

typedef struct {
    bool transfer_pak_present;
    bool cartridge_present;
    bool header_valid;
    bool battery_save;
    char title[TPAK_TITLE_MAX];
    uint8_t cartridge_type;
    uint8_t rom_size_code;
    uint8_t ram_size_code;
    uint32_t ram_bytes;
    char error[96];
} tpak_cart_info_t;

uint32_t tpak_ram_size_bytes(uint8_t cartridge_type, uint8_t ram_size_code);
bool tpak_cart_has_battery(uint8_t cartridge_type);
void tpak_sanitize_title(const char *title, char *out, size_t out_size);
void tpak_build_save_path(const char *title, char *out, size_t out_size);

bool tpak_probe_cartridge(int controller, tpak_cart_info_t *info);
bool tpak_backup_save(int controller, const tpak_cart_info_t *info, char *error, size_t error_size);
bool tpak_restore_save(int controller, const tpak_cart_info_t *info, char *error, size_t error_size);

#endif /* TPAK_SAVE_H__ */
