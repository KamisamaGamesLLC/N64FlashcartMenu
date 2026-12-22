/**
 * @file bookkeeping.c
 * @brief Bookkeeping functions for history and favorites
 * @ingroup menu
 */

#include <libdragon.h>
#include <string.h>
#include "ini_parser.h"

#include "bookkeeping.h"
#include "utils/fs.h"
#include "path.h"

/** @brief Upper bound for history.ini so a corrupt file cannot exhaust RAM. */
#define BOOKKEEPING_INI_MAX_BYTES (128 * 1024)

static char *history_path = NULL;
static bookkeeping_t init;

static void bookkeeping_clear_item(bookkeeping_item_t *item, bool leave_null);

/**
 * @brief Initialize the bookkeeping system with the specified path.
 * 
 * @param path Path to the history file.
 */
void bookkeeping_init (char *path) {
    if (history_path) {
        free(history_path);
    }
    history_path = strdup(path);
}

static bool bookkeeping_type_is_valid(int type) {
    return (type == BOOKKEEPING_TYPE_ROM) ||
           (type == BOOKKEEPING_TYPE_DISK) ||
           (type == BOOKKEEPING_TYPE_PATCH);
}

static void bookkeeping_reset_list(bookkeeping_item_t *list, uint16_t count) {
    if ((list == NULL) || (count == 0)) {
        return;
    }

    for (uint16_t i = 0; i < count; i++) {
        bookkeeping_clear_item(&list[i], true);
    }
}

static void bookkeeping_ini_load_list(bookkeeping_item_t *list, uint16_t count, ini_t *ini, const char *group) {
    char buf[64];
    uint16_t used = 0;

    if ((list == NULL) || (count == 0) || (ini == NULL) || (group == NULL)) {
        return;
    }

    bookkeeping_reset_list(list, count);

    /* Read every stored slot, including the BOOKKEEPING_LEGACY_COUNT layout
     * older menus wrote. Empty or invalid slots are skipped so later valid
     * entries still load. Missing keys from a truncated file default to empty. */
    for (uint16_t i = 0; i < count; i++) {
        const char *primary;
        const char *secondary;
        int type;

        snprintf(buf, sizeof(buf), "%d_primary_path", i);
        primary = ini_get_string(ini, group, buf, "");

        snprintf(buf, sizeof(buf), "%d_secondary_path", i);
        secondary = ini_get_string(ini, group, buf, "");

        snprintf(buf, sizeof(buf), "%d_type", i);
        type = ini_get_int(ini, group, buf, BOOKKEEPING_TYPE_EMPTY);

        if ((primary == NULL) || (primary[0] == '\0') || !bookkeeping_type_is_valid(type)) {
            continue;
        }

        if (used >= count) {
            break;
        }

        list[used].primary_path = path_create(primary);
        list[used].secondary_path = path_create((secondary != NULL) ? secondary : "");
        list[used].bookkeeping_type = (bookkeeping_item_types_t) type;
        used++;
    }
}

/**
 * @brief Load the bookkeeping history and favorites from the history file.
 * 
 * @param history Pointer to the bookkeeping structure.
 */
void bookkeeping_load (bookkeeping_t *history) {
    int64_t file_size;

    if (history == NULL) {
        return;
    }

    bookkeeping_reset_list(history->history_items, HISTORY_COUNT);
    bookkeeping_reset_list(history->favorite_items, FAVORITES_COUNT);

    if ((history_path == NULL) || !file_exists(history_path)) {
        bookkeeping_save(&init);
        return;
    }

    file_size = file_get_size(history_path);
    if ((file_size < 0) || (file_size > BOOKKEEPING_INI_MAX_BYTES)) {
        debugf("[BOOKKEEPING] Refusing to load history file of size %lld\n", (long long) file_size);
        return;
    }

    ini_t *bookkeeping_ini = ini_try_load(history_path);
    if (bookkeeping_ini == NULL) {
        debugf("[BOOKKEEPING] Failed to load INI from %s\n", history_path);
        return;
    }
    bookkeeping_ini_load_list(history->history_items, HISTORY_COUNT, bookkeeping_ini, "history");
    bookkeeping_ini_load_list(history->favorite_items, FAVORITES_COUNT, bookkeeping_ini, "favorite");

    ini_free(bookkeeping_ini);
}

/**
 * @brief Save a list of bookkeeping items to an INI file.
 * 
 * @param list Pointer to the list of bookkeeping items.
 * @param count Number of items in the list.
 * @param ini Pointer to the INI file structure.
 * @param group Name of the group in the INI file.
 */
static void bookkeeping_ini_save_list(bookkeeping_item_t *list, uint16_t count, ini_t *ini, const char *group) {
    char buf[64];
    if ((list == NULL) || (ini == NULL) || (group == NULL) || (count == 0)) {
        return;
    }

    for(uint16_t i = 0; i < count; i++) {
        snprintf(buf, sizeof(buf), "%d_primary_path", i);
        path_t* path = list[i].primary_path;
        ini_set_string(ini, group, buf, path != NULL ? path_get(path) : "");   

        snprintf(buf, sizeof(buf), "%d_secondary_path", i);
        path = list[i].secondary_path;
        ini_set_string(ini, group, buf, path != NULL ? path_get(path) : "");   

        snprintf(buf, sizeof(buf), "%d_type", i);
        ini_set_int(ini, group, buf, list[i].bookkeeping_type);
    }
}

/**
 * @brief Save the bookkeeping history and favorites to the history file.
 * 
 * @param history Pointer to the bookkeeping structure.
 */
void bookkeeping_save (bookkeeping_t *history) {
    if ((history == NULL) || (history_path == NULL)) {
        return;
    }

    ini_t *bookkeeping_ini = ini_create();
    if (bookkeeping_ini == NULL) {
        debugf("[BOOKKEEPING] Failed to create INI structure\n");
        return;
    }
    bookkeeping_ini_save_list(history->history_items, HISTORY_COUNT, bookkeeping_ini, "history");
    bookkeeping_ini_save_list(history->favorite_items, FAVORITES_COUNT, bookkeeping_ini, "favorite");
    if (!ini_save(bookkeeping_ini, history_path)) {
        debugf("[BOOKKEEPING] Failed to save history to %s\n", history_path);
    }
    ini_free(bookkeeping_ini); 
}

/**
 * @brief Check if two bookkeeping items match.
 * 
 * @param left Pointer to the first bookkeeping item.
 * @param right Pointer to the second bookkeeping item.
 * @return true if the items match, false otherwise.
 */
static bool bookkeeping_item_match(bookkeeping_item_t *left, bookkeeping_item_t *right) {
    if(left != NULL && right != NULL) {
        return path_are_match(left->primary_path, right->primary_path) && path_are_match(left->secondary_path, right->secondary_path) && left->bookkeeping_type == right->bookkeeping_type;
    }

    return false;
}

/**
 * @brief Clear a bookkeeping item.
 * 
 * @param item Pointer to the bookkeeping item.
 * @param leave_null Flag indicating whether to leave the paths as NULL.
 */
static void bookkeeping_clear_item(bookkeeping_item_t *item, bool leave_null) {
    if(item->primary_path != NULL){
        path_free(item->primary_path);

        if(leave_null) {
            item->primary_path = NULL;
        } else {
            item->primary_path = path_create("");
        }
    }
    if(item->secondary_path != NULL){
        path_free(item->secondary_path);

        if(leave_null) {
            item->secondary_path = NULL;
        } else {
            item->secondary_path = path_create("");
        }
    }
    item->bookkeeping_type = BOOKKEEPING_TYPE_EMPTY;
}

/**
 * @brief Copy a bookkeeping item.
 * 
 * @param source Pointer to the source bookkeeping item.
 * @param destination Pointer to the destination bookkeeping item.
 */
static void bookkeeping_copy_item(bookkeeping_item_t *source, bookkeeping_item_t *destination) {
    bookkeeping_clear_item(destination, true);

    destination->primary_path =  source->primary_path != NULL ? path_clone(source->primary_path) : path_create("");   
    destination->secondary_path = source->secondary_path != NULL ? path_clone(source->secondary_path) : path_create("");
    destination->bookkeeping_type = source->bookkeeping_type;
}

/**
 * @brief Move bookkeeping items down in the list.
 * 
 * @param list Pointer to the list of bookkeeping items.
 * @param start Start index.
 * @param end End index.
 */
static void bookkeeping_move_items_down(bookkeeping_item_t *list, int start, int end) {
    int current = end;

    if ((list == NULL) || (start < 0) || (end < start)) {
        return;
    }

    do {
        if(current <= start || current < 0) {
            break;
        }        

        bookkeeping_copy_item(&list[current - 1], &list[current]);
        current--;
    } while(true);
}

/**
 * @brief Move bookkeeping items up in the list.
 * 
 * @param list Pointer to the list of bookkeeping items.
 * @param start Start index.
 * @param end End index.
 */
static void bookkeeping_move_items_up(bookkeeping_item_t *list, int start, int end) {
    int current = start;

    if ((list == NULL) || (start < 0) || (end < start)) {
        return;
    }

    do {
        if(current >= end) {
            break;
        }        

        bookkeeping_copy_item(&list[current + 1], &list[current]);
        current++;
    } while(true);
}

/**
 * @brief Insert a bookkeeping item at the top of the list.
 * 
 * @param list Pointer to the list of bookkeeping items.
 * @param count Number of items in the list.
 * @param new_item Pointer to the new bookkeeping item.
 */
static void bookkeeping_insert_top(bookkeeping_item_t *list, int count, bookkeeping_item_t *new_item) {
    if ((list == NULL) || (new_item == NULL) || (count <= 0)) {
        return;
    }

    // if it matches the top of the list already then nothing to do
    if(bookkeeping_item_match(&list[0], new_item)) {
        return;
    }

    // if the top isn't empty then we need to move things around
    if(list[0].bookkeeping_type != BOOKKEEPING_TYPE_EMPTY) {
        int found_at = -1;
        for(int i = 1; i < count; i++) {
            if(bookkeeping_item_match(&list[i], new_item)){
                found_at = i;
                break;
            }
        }

        if(found_at == -1) {
            bookkeeping_move_items_down(list, 0, count - 1);
        } else {
            bookkeeping_move_items_down(list, 0, found_at);
        }
    }
    
    bookkeeping_copy_item(new_item, &list[0]);
}

/**
 * @brief Add a new item to the bookkeeping history.
 * 
 * @param bookkeeping Pointer to the bookkeeping structure.
 * @param primary_path Pointer to the primary path.
 * @param secondary_path Pointer to the secondary path.
 * @param type The type of the bookkeeping item.
 */
void bookkeeping_history_add(bookkeeping_t *bookkeeping, path_t *primary_path, path_t *secondary_path, bookkeeping_item_types_t type) {
    if (bookkeeping == NULL) {
        return;
    }

    bookkeeping_item_t new_item = {
        .primary_path = primary_path,
        .secondary_path = secondary_path,
        .bookkeeping_type = type
    };

    bookkeeping_insert_top(bookkeeping->history_items, HISTORY_COUNT, &new_item);
    bookkeeping_save(bookkeeping);
}

/**
 * @brief Add a new item to the bookkeeping favorites.
 * 
 * @param bookkeeping Pointer to the bookkeeping structure.
 * @param primary_path Pointer to the primary path.
 * @param secondary_path Pointer to the secondary path.
 * @param type The type of the bookkeeping item.
 */
void bookkeeping_favorite_add(bookkeeping_t *bookkeeping, path_t *primary_path, path_t *secondary_path, bookkeeping_item_types_t type) {
    if (bookkeeping == NULL) {
        return;
    }

    bookkeeping_item_t new_item = {
        .primary_path = primary_path,
        .secondary_path = secondary_path,
        .bookkeeping_type = type
    };

    bookkeeping_insert_top(bookkeeping->favorite_items, FAVORITES_COUNT, &new_item);
    bookkeeping_save(bookkeeping);
}

/**
 * @brief Remove an item from the bookkeeping favorites.
 * 
 * @param bookkeeping Pointer to the bookkeeping structure.
 * @param selection Index of the item to remove.
 */
void bookkeeping_favorite_remove(bookkeeping_t *bookkeeping, int selection) {
    if ((bookkeeping == NULL) || (selection < 0) || (selection >= FAVORITES_COUNT)) {
        return;
    }

    if(bookkeeping->favorite_items[selection].bookkeeping_type != BOOKKEEPING_TYPE_EMPTY) {
        bookkeeping_move_items_up(bookkeeping->favorite_items, selection, FAVORITES_COUNT - 1);
        bookkeeping_clear_item(&bookkeeping->favorite_items[FAVORITES_COUNT - 1], true);
        bookkeeping_save(bookkeeping);
    }
}
