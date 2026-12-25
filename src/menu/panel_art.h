#ifndef PANEL_ART_H__
#define PANEL_ART_H__

#include <rdk.h>
#include <stdbool.h>
#include <stdint.h>

#define PANEL_ART_WIDTH 64
#define PANEL_ART_HEIGHT 88
#define PANEL_ART_ADDRESS 0x807E2000u
#define PANEL_ART_MAGIC 0x41525431u

void panel_art_clear(void);
void panel_art_capture_surface(surface_t *image);
void panel_art_capture_emblem(void);
void panel_art_capture_name(const char *filename, const char *header_title, const char *game_code);
bool panel_art_ready(void);
const uint16_t *panel_art_pixels(void);

#endif
