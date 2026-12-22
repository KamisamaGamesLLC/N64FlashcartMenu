/**
 * @file tpak_save.c
 * @brief Transfer Pak Game Boy cartridge save helpers.
 * @ingroup menu
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include "tpak_save.h"
#include "utils/fs.h"

#define TPAK_BLOCK 0x20
#define GB_RAM_ENABLE 0x0000
#define GB_RAM_BANK 0x4000
#define GB_RAM_START 0xA000
#define GB_RAM_BANK_SIZE 0x2000

uint32_t tpak_ram_size_bytes(uint8_t cartridge_type, uint8_t ram_size_code) {
    if ((cartridge_type == GB_MBC2) || (cartridge_type == GB_MBC2_BATTERY)) {
        return 512;
    }

    switch (ram_size_code) {
        case GB_RAM_2KB: return 2 * 1024;
        case GB_RAM_8KB: return 8 * 1024;
        case GB_RAM_32KB: return 32 * 1024;
        case GB_RAM_128KB: return 128 * 1024;
        case GB_RAM_64KB: return 64 * 1024;
        default: return 0;
    }
}

bool tpak_cart_has_battery(uint8_t cartridge_type) {
    switch (cartridge_type) {
        case GB_MBC1_RAM_BATTERY:
        case GB_MBC2_BATTERY:
        case GB_ROM_RAM_BATTERY:
        case GB_MMM01_RAM_BATTERY:
        case GB_MBC3_TIMER_BATTERY:
        case GB_MBC3_TIMER_RAM_BATTERY:
        case GB_MBC3_RAM_BATTERY:
        case GB_MBC5_RAM_BATTERY:
        case GB_MBC5_RUMBLE_RAM_BATTERY:
        case GB_HUC1_RAM_BATTERY:
            return true;
        default:
            return false;
    }
}

void tpak_sanitize_title(const char *title, char *out, size_t out_size) {
    size_t used = 0;

    if ((out == NULL) || (out_size == 0)) {
        return;
    }

    out[0] = '\0';
    if (title == NULL) {
        snprintf(out, out_size, "UNKNOWN");
        return;
    }

    for (size_t i = 0; (title[i] != '\0') && (used + 1 < out_size) && (i < 16); i++) {
        unsigned char ch = (unsigned char) title[i];
        if (isalnum(ch)) {
            out[used++] = (char) ch;
        } else if ((ch == ' ') || (ch == '-') || (ch == '_')) {
            out[used++] = '_';
        }
    }

    if (used == 0) {
        snprintf(out, out_size, "UNKNOWN");
        return;
    }

    out[used] = '\0';
}

void tpak_build_save_path(const char *title, char *out, size_t out_size) {
    char safe[TPAK_TITLE_MAX];
    tpak_sanitize_title(title, safe, sizeof(safe));
    snprintf(out, out_size, "%s/%s.sav", TPAK_SAVE_DIR, safe);
}

static void set_error(char *error, size_t error_size, const char *message) {
    if ((error != NULL) && (error_size > 0)) {
        snprintf(error, error_size, "%s", message ? message : "Transfer Pak error");
    }
}

static int gb_write_register(int controller, uint16_t address, uint8_t value) {
    uint8_t block[TPAK_BLOCK];
    memset(block, value, sizeof(block));
    return tpak_write(controller, address, block, sizeof(block));
}

static bool tpak_enable_ram(int controller, bool enable) {
    return gb_write_register(controller, GB_RAM_ENABLE, enable ? 0x0A : 0x00) == 0;
}

static bool tpak_select_ram_bank(int controller, uint8_t cartridge_type, uint8_t bank) {
    if ((cartridge_type == GB_MBC2) || (cartridge_type == GB_MBC2_BATTERY) ||
        (cartridge_type == GB_ROM_RAM) || (cartridge_type == GB_ROM_RAM_BATTERY)) {
        return true;
    }
    return gb_write_register(controller, GB_RAM_BANK, bank) == 0;
}

bool tpak_probe_cartridge(int controller, tpak_cart_info_t *info) {
    struct gameboy_cartridge_header header;
    int result;

    if ((info == NULL) || (controller < 0) || (controller > 3)) {
        return false;
    }

    memset(info, 0, sizeof(*info));

    if (joypad_get_accessory_type(controller) != JOYPAD_ACCESSORY_TYPE_TRANSFER_PAK) {
        set_error(info->error, sizeof(info->error), "No Transfer Pak in this controller");
        return false;
    }
    info->transfer_pak_present = true;

    result = tpak_init(controller);
    if (result == TPAK_ERROR_NO_CARTRIDGE) {
        set_error(info->error, sizeof(info->error), "Transfer Pak has no Game Boy cartridge");
        return false;
    }
    if (result != 0) {
        set_error(info->error, sizeof(info->error), "Could not start the Transfer Pak");
        tpak_set_power(controller, false);
        return false;
    }
    info->cartridge_present = true;

    result = tpak_get_cartridge_header(controller, &header);
    if ((result != 0) || !tpak_check_header(&header)) {
        set_error(info->error, sizeof(info->error), "Could not read a valid Game Boy header");
        tpak_set_power(controller, false);
        return false;
    }

    info->header_valid = true;
    memcpy(info->title, header.title, 16);
    info->title[16] = '\0';
    for (int i = 15; i >= 0; i--) {
        if ((info->title[i] == '\0') || (info->title[i] == ' ')) {
            info->title[i] = '\0';
        } else {
            break;
        }
    }

    info->cartridge_type = (uint8_t) header.cartridge_type;
    info->rom_size_code = (uint8_t) header.rom_size_code;
    info->ram_size_code = (uint8_t) header.ram_size_code;
    info->ram_bytes = tpak_ram_size_bytes(info->cartridge_type, info->ram_size_code);
    info->battery_save = tpak_cart_has_battery(info->cartridge_type) && (info->ram_bytes > 0);

    tpak_set_power(controller, false);
    return true;
}

static bool tpak_transfer_ram(int controller, const tpak_cart_info_t *info, uint8_t *buffer, bool write, char *error, size_t error_size) {
    uint32_t remaining;
    uint32_t offset = 0;
    uint8_t bank = 0;

    if ((info == NULL) || (buffer == NULL) || (info->ram_bytes == 0) || (info->ram_bytes > TPAK_RAM_MAX_BYTES)) {
        set_error(error, error_size, "This cartridge has no supported save RAM");
        return false;
    }
    if ((info->ram_bytes % TPAK_BLOCK) != 0) {
        set_error(error, error_size, "Save RAM size is not Transfer Pak aligned");
        return false;
    }

    if (tpak_init(controller) != 0) {
        set_error(error, error_size, "Could not start the Transfer Pak");
        return false;
    }
    if (!tpak_enable_ram(controller, true)) {
        set_error(error, error_size, "Could not enable cartridge save RAM");
        tpak_set_power(controller, false);
        return false;
    }

    remaining = info->ram_bytes;
    while (remaining > 0) {
        uint32_t chunk = remaining > GB_RAM_BANK_SIZE ? GB_RAM_BANK_SIZE : remaining;
        if (!tpak_select_ram_bank(controller, info->cartridge_type, bank)) {
            set_error(error, error_size, "Could not select a save RAM bank");
            tpak_enable_ram(controller, false);
            tpak_set_power(controller, false);
            return false;
        }

        int result = write
            ? tpak_write(controller, GB_RAM_START, buffer + offset, (uint16_t) chunk)
            : tpak_read(controller, GB_RAM_START, buffer + offset, (uint16_t) chunk);
        if (result != 0) {
            set_error(error, error_size, write ? "Could not write cartridge save RAM" : "Could not read cartridge save RAM");
            tpak_enable_ram(controller, false);
            tpak_set_power(controller, false);
            return false;
        }

        remaining -= chunk;
        offset += chunk;
        bank++;
        if (bank > 16) {
            break;
        }
    }

    tpak_enable_ram(controller, false);
    tpak_set_power(controller, false);
    return remaining == 0;
}

bool tpak_backup_save(int controller, const tpak_cart_info_t *info, char *error, size_t error_size) {
    uint8_t *buffer;
    char path[TPAK_SAVE_PATH_MAX];
    FILE *file;
    size_t written;

    if ((info == NULL) || !info->battery_save) {
        set_error(error, error_size, "This cartridge has no battery save to back up");
        return false;
    }

    buffer = malloc(info->ram_bytes);
    if (buffer == NULL) {
        set_error(error, error_size, "Not enough memory to back up the save");
        return false;
    }

    if (!tpak_transfer_ram(controller, info, buffer, false, error, error_size)) {
        free(buffer);
        return false;
    }

    directory_create(TPAK_SAVE_DIR);
    tpak_build_save_path(info->title, path, sizeof(path));
    file = fopen(path, "wb");
    if (file == NULL) {
        free(buffer);
        set_error(error, error_size, "Could not create the save file on SD");
        return false;
    }

    written = fwrite(buffer, 1, info->ram_bytes, file);
    fclose(file);
    free(buffer);

    if (written != info->ram_bytes) {
        set_error(error, error_size, "Save file on SD is incomplete");
        return false;
    }
    return true;
}

bool tpak_restore_save(int controller, const tpak_cart_info_t *info, char *error, size_t error_size) {
    uint8_t *buffer;
    uint8_t *verify;
    char path[TPAK_SAVE_PATH_MAX];
    FILE *file;
    size_t read_count;
    int64_t file_size;

    if ((info == NULL) || !info->battery_save) {
        set_error(error, error_size, "This cartridge has no battery save to restore");
        return false;
    }

    tpak_build_save_path(info->title, path, sizeof(path));
    file_size = file_get_size(path);
    if (file_size != (int64_t) info->ram_bytes) {
        set_error(error, error_size, "No matching save file, or the file size is wrong");
        return false;
    }

    buffer = malloc(info->ram_bytes);
    verify = malloc(info->ram_bytes);
    if ((buffer == NULL) || (verify == NULL)) {
        free(buffer);
        free(verify);
        set_error(error, error_size, "Not enough memory to restore the save");
        return false;
    }

    file = fopen(path, "rb");
    if (file == NULL) {
        free(buffer);
        free(verify);
        set_error(error, error_size, "Could not open the save file on SD");
        return false;
    }
    read_count = fread(buffer, 1, info->ram_bytes, file);
    fclose(file);
    if (read_count != info->ram_bytes) {
        free(buffer);
        free(verify);
        set_error(error, error_size, "Could not read the save file on SD");
        return false;
    }

    if (!tpak_transfer_ram(controller, info, buffer, true, error, error_size) ||
        !tpak_transfer_ram(controller, info, verify, false, error, error_size) ||
        (memcmp(buffer, verify, info->ram_bytes) != 0)) {
        if ((error != NULL) && (error[0] == '\0')) {
            set_error(error, error_size, "Restored save did not match the SD file");
        }
        free(buffer);
        free(verify);
        return false;
    }

    free(buffer);
    free(verify);
    return true;
}
