/**
 * @file igr.h
 * @brief In-game reset payload generator.
 * @ingroup boot
 */

#ifndef IGR_H__
#define IGR_H__

#include "boot_io.h"

/**
 * @brief Append the in-game reset payload to the cheat engine buffer.
 *
 * The payload runs from the cheat engine exception path, checks for a VI
 * interrupt, reads controller 1 buttons from PIF RAM, and jumps to the N64
 * reset vector when L+R+Z+A+B+Start are held.
 *
 * @param engine_p Pointer to the engine write pointer, updated in place.
 */
void igr_append_payload(io32_t **engine_p);

#endif /* IGR_H__ */
