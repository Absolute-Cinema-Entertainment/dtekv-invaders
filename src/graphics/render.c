// Rendering-related code.

#include "render.h"
#include "../dtek-v.h"
#include "../main.h"
#include "../map.h"
#include "../sprites.h"
#include "../tick.h"
#include "anim.h"
#include "vga.h"

#ifdef DEBUG_RENDER_LIMITED
#include "../../lib/time4riscv/dtekv-lib.h"
#endif

#ifdef PROFILE
#include "../profile.h"
#endif

#include <stdint.h>

// The number of times the background has been rendered
// since the last time it changed.
//
// If less than 2, it must be re-rendered the next frame
// to overwrite leftover content from previous backgrounds.
uint8_t rendered_background = 0;

// Resolution of a map tile on the screen.
static const uint16_t tile_words_x = VGA_WORDS_X / MAP_WIDTH;
static const uint16_t tile_pixels_y = VGA_RES_Y / (MAP_HEIGHT + 1);

// Resolution of a background texture texel on the screen.
static const uint16_t background_texel_pixels_y = VGA_RES_Y / BACKGROUND_RES_Y;
static const uint16_t background_texel_words_x = VGA_WORDS_X / BACKGROUND_RES_X;

// Margin around a sprite in a tile.
static const uint16_t sprite_margin_words_x =
    (tile_words_x - SPRITE_WORDS_X) / 2U;
static const uint16_t sprite_margin_pixels_y =
    (tile_pixels_y - SPRITE_RES) / 2U;

// Set `origin_word_x` and `origin_pixel_y` to the coordinates of the lowest
// indexed pixel in a sprite
// in the tile at map coordinates `tile_x` and `tile_y`.
static void sprite_origin(const uint8_t tile_x, const uint8_t tile_y,
                          uint16_t *origin_word_x, uint16_t *origin_pixel_y) {
  *origin_word_x = (tile_x * tile_words_x) + sprite_margin_words_x;
  *origin_pixel_y = (tile_y * tile_pixels_y) + sprite_margin_pixels_y;
}

// Render the sprite `sprite` in the tile
// at tile coordinates `tile_x` and `tile_y` to the backbuffer.
//
// The margins around the sprite are not re-rendered.
static void render_tile(const uint8_t tile_x, const uint8_t tile_y,
                        const uint32_t *sprite) {
  volatile uint32_t *back_buf = get_back_buf();

  uint16_t origin_word_x;
  uint16_t origin_pixel_y;
  sprite_origin(tile_x, tile_y, &origin_word_x, &origin_pixel_y);

  // Just some value containing both the X and Y coordinates of the tile.
  const uint32_t tile_pos = jitter_tile_pos(tile_x, tile_y);

  clean_jitter_traces(tile_pos, origin_pixel_y, origin_word_x, back_buf);

  origin_pixel_y += jitter(hashed_tick_count, tile_pos);

  for (uint16_t y = 0; y < SPRITE_RES; y++) {
    const uint32_t offset_y = origin_pixel_y + y;
    const uint32_t offset_i = (offset_y * VGA_WORDS_X) + origin_word_x;

    const uint8_t sprite_offset_i = y * SPRITE_WORDS_X;

    for (uint16_t x = 0; x < SPRITE_WORDS_X; x++) {
      back_buf[offset_i + x] = sprite[sprite_offset_i + x];
    }
  }
}

// Clear the tile at tile coordinates `tile_x` and `tile_y` to
// the `GAME` background color in the backbuffer.
// This only affects the part of the tile that may be covered by a sprite.
static void render_empty_tile(const uint8_t tile_x, const uint8_t tile_y) {
  uint16_t origin_word_x;
  uint16_t origin_pixel_y;
  sprite_origin(tile_x, tile_y, &origin_word_x, &origin_pixel_y);

  volatile uint32_t *back_buf = get_back_buf();

  clean_jitter_traces(jitter_tile_pos(tile_x, tile_y), origin_pixel_y,
                      origin_word_x, back_buf);

  for (uint16_t y = 0; y < SPRITE_RES; y++) {
    const uint32_t offset_y = y + origin_pixel_y;
    const uint32_t offset_i = (offset_y * VGA_WORDS_X) + origin_word_x;

    for (uint16_t x = 0; x < SPRITE_WORDS_X; x++) {
      back_buf[offset_i + x] = 0;
    }
  }
}

// Render the sprite at map coordinates `tile_x` and `tile_y`
// to the backbuffer.
static void render_map_tile(const uint8_t tile_x, const uint8_t tile_y) {
  const Entity entity = map[tile_y][tile_x];

  // GCC warns if we don't initialize
  // this here. It may be changed later.
  uint32_t *sprite = (uint32_t *)w_player_ship;

  uint8_t health = entity.health;

  switch (entity.kind) {
  case NONE: {
    render_empty_tile(tile_x, tile_y);
    return;
  }
  case PROJECTILE:
    sprite = (uint32_t *)((entity.direction == UP) ? w_player_bullet
                                                   : w_ranged_invader_bullet);
    break;
  case PLAYER:
    health += 1; // Since player ships are still visible when dead.
    break;
  case RANDOM_INVADER:
    sprite = (uint32_t *)w_random_invader;
    break;
  case RANGED_INVADER:
    sprite = (uint32_t *)w_ranged_invader;
    break;
  case FALLING_INVADER:
    sprite = (uint32_t *)w_falling_invader;
    break;
  case METEORITE:
    sprite = (uint32_t *)w_meteorite;
    break;
  case POWERUP:
    sprite = (uint32_t *)w_powerup;
    break;
  }

  sprite += ((uint16_t)health - (uint16_t)1) * SPRITE_WORDS;

  render_tile(tile_x, tile_y, sprite);
}

// Render a health bar of hearts based on the current player health
// to the backbuffer.
static void render_player_hearts() {
  for (uint8_t heart = 0; heart < (uint8_t)PLAYER_HEALTH; heart++) {
    if (heart < player_health) {
      render_tile(heart, MAP_HEIGHT, (uint32_t *)w_player_heart);
    } else {
      render_empty_tile(heart, MAP_HEIGHT);
    }
  }
}

// Render a bar of powerup icons based on the current time remaining
// to the backbuffer.
static void render_powerup_time() {
  const uint8_t map_end = MAP_WIDTH - 1;

  for (uint8_t point = 0; point < (uint8_t)POWERUP_DURATION; point++) {
    if (point < powerup_time) {
      render_tile(map_end - point, MAP_HEIGHT, (uint32_t *)w_powerup);
    } else {
      render_empty_tile(map_end - point, MAP_HEIGHT);
    }
  }
}

// Start a new frame, render the entire current scene to the backbuffer
// and trigger a VGA swap when no previous one is in progress.
//
// First in a frame, the background is rendered if necessary (determined by the
// number of frames since the scene was changed), then the entire map is
// rendered in tiles (the same size as the slots where each entity can be
// positioned), where each tile contains the sprite of one entity. The spaces
// between the sprites are not re-rendered. Hearts in the player's health bar
// and powerup icons showing the powerup cooldown are also rendered in the same
// way one row below the map.
//
// When rendering is done, wait until the VGA DMA
// controller has finished swapping the screenbuffer and the backbuffer not
// being rendered to. The address of the now most recently rendered backbuffer
// is then written to the VGA DMA controller, a new swap is triggered, and the
// buffer that was most recently displayed becomes the backbuffer being rendered
// to next frame.
void render_scene() {
#ifdef PROFILE
  begin_profile();
#endif

  // Start new frame.
  back_buf_index = !back_buf_index;

  volatile uint32_t *back_buf = get_back_buf(); // The new backbuffer.

  if (rendered_background < (uint8_t)2) {
    const uint8_t (*background)[BACKGROUND_RES_Y][BACKGROUND_RES_X] =
        &start_game;

    rendered_background += 1;

    switch (curr_scene) {
    case GAME: {
      // Clear the background to black instead of using a texture.
      for (uint32_t j = 0; j < VGA_WORDS; j++) {
        back_buf[j] = 0;
      }
      break;
    }
    case START: {
      break;
    }
    case GAME_OVER: {
      background = &game_over;
      break;
    }
    case PAUSE: {
      background = &pause;
      break;
    }
    case WIN: {
      background = &win;
      break;
    }
    }

    if (curr_scene != GAME) {
      // Copy the background texture upscaled to the VGA screen.
      for (uint16_t texel_y = 0; texel_y < (uint16_t)BACKGROUND_RES_Y;
           texel_y++) {
        for (uint16_t texel_x = 0; texel_x < (uint16_t)BACKGROUND_RES_X;
             texel_x++) {
          const uint32_t texel = (uint32_t)((*background)[texel_y][texel_x]);
          const uint32_t splat_texel =
              texel | (texel << 8U) | (texel << 16U) |
              (texel << 24U); // `texel` copied 4 times into a word.

          const uint32_t origin_pixel_y = texel_y * background_texel_pixels_y;
          const uint32_t origin_word_x = texel_x * background_texel_words_x;

          // Fill the whole area covered by this texel with its color.
          for (uint16_t y = 0; y < background_texel_pixels_y; y++) {
            const uint32_t offset_y = y + origin_pixel_y;
            const uint32_t offset_i = (offset_y * VGA_WORDS_X) + origin_word_x;

            for (uint16_t x = 0; x < background_texel_words_x; x++) {
              back_buf[offset_i + x] = splat_texel;
            }
          }
        }
      }
    }
  }

  if (curr_scene == GAME) {
    // Render map.
    for (uint8_t y = 0; y < (uint8_t)MAP_HEIGHT; y++) {
      for (uint8_t x = 0; x < (uint8_t)MAP_WIDTH; x++) {
        render_map_tile(x, y);
      }
    }

    render_player_hearts();
    render_powerup_time();

#ifdef DEBUG_RENDER_LIMITED
    bool render_limited = true;
#endif

#ifdef PROFILE
    finish_profile();
#endif

    while (vga_swapping()) {
#ifdef DEBUG_RENDER_LIMITED
      render_limited = false;
#endif

      // Wait for previous frame's swap to finish.
    };

    dtekv_vga_ctl[1] = (uint32_t)(uintptr_t)
        back_buf; // Update the backbuffer pointer to the new backbuffer.

    vga_trigger_swap();

#ifdef DEBUG_RENDER_LIMITED
    if (render_limited) {
      print("Render limited!\n");
    } else {
      print("Not render limited!\n");
    }
#endif
  }
}
