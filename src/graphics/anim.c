// Code for the sprite "jitter" animation.

#include "anim.h"

#include "../rand.h"
#include "../sprites.h"
#include "../tick.h"
#include "vga.h"

#include <stdint.h>

// Returns a value containing both the X and Y coordinates of the tile to be
// used as `tile_pos` in jitter-related functions.
uint32_t jitter_tile_pos(const uint8_t tile_x, const uint8_t tile_y) {
  return tile_x | (tile_y << 16);
}

// Y-axis offset for the "jitter" idle animation.
int16_t jitter(const uint32_t hashed_tick_count, const uint32_t tile_pos) {
  const uint16_t random = (uint16_t)pcg_1(hashed_tick_count + tile_pos);

  if ((random >> 8U) == (uint8_t)0) { // 1/256 chance.
    return (((int16_t)random & (int16_t)1) * (int16_t)2) - (int16_t)1;
  }
  return 0;
}

// Clear any pixels left colored by a jittering sprite in this tile
// during the last frame to the `GAME` background color.
void clean_jitter_traces(const uint32_t tile_pos, const uint16_t origin_pixel_y,
                         const uint16_t origin_word_x,
                         volatile uint32_t *back_buf) {
  const int16_t last_jitter = jitter(last_hashed_tick_count, tile_pos);

  if (last_jitter != (int16_t)0) {
    const uint32_t offset_y =
        (int16_t)origin_pixel_y +
        ((last_jitter == (int16_t)1) ? (int16_t)SPRITE_RES : (int16_t)-1);

    const uint32_t offset_i = (offset_y * VGA_WORDS_X) + origin_word_x;

    for (uint16_t x = 0; x < SPRITE_WORDS_X; x++) {
      back_buf[offset_i + x] = 0; // Clear to the `GAME` background color.
    }
  }
}
