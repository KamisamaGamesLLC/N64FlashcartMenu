#ifndef CARD_NAME_H__
#define CARD_NAME_H__

#include <rdk.h>
#include <stdbool.h>

void card_display_name(const char *filename, const char *header_title, const char *game_code, char *out, size_t out_size);
void card_name_draw(int x, int y, int w, int h, const char *name);
surface_t *card_name_render(int w, int h, const char *name);

#endif
