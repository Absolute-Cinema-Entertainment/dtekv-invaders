// Sprite textures have been added both students.

#pragma once

#include "map.h"

#include <stdint.h>

// Resolution of a tile sprite in both axes.
#define SPRITE_RES ((uint8_t)16)

// X-axis resolution of a sprite in words (4 pixels).
#define SPRITE_WORDS_X ((uint8_t)4)

// Total number of words in a sprite.
#define SPRITE_WORDS ((uint8_t)64)

// Resolution of a background texture.
#define BACKGROUND_RES_X 40
#define BACKGROUND_RES_Y 30

// Sprite textures made by both students.
extern const uint32_t w_player_ship[(SHIP_HEALTH + 1) * SPRITE_RES][SPRITE_WORDS_X];

extern const uint32_t w_random_invader[RANDOM_HEALTH * SPRITE_RES][SPRITE_WORDS_X];
extern const uint32_t w_ranged_invader[RANGED_HEALTH * SPRITE_RES][SPRITE_WORDS_X];
extern const uint32_t w_falling_invader[FALLING_HEALTH * SPRITE_RES][SPRITE_WORDS_X];

extern const uint32_t w_meteorite[METEORITE_HEALTH * SPRITE_RES][SPRITE_WORDS_X];
extern const uint32_t w_powerup[POWERUP_HEALTH * SPRITE_RES][SPRITE_WORDS_X];

extern const uint32_t w_player_bullet[SPRITE_RES][SPRITE_WORDS_X];
extern const uint32_t w_ranged_invader_bullet[SPRITE_RES][SPRITE_WORDS_X];

extern const uint32_t w_player_heart[SPRITE_RES][SPRITE_WORDS_X];

extern const uint8_t game_over[BACKGROUND_RES_Y][BACKGROUND_RES_X];
extern const uint8_t start_game[BACKGROUND_RES_Y][BACKGROUND_RES_X];
extern const uint8_t pause[BACKGROUND_RES_Y][BACKGROUND_RES_X];
extern const uint8_t win[BACKGROUND_RES_Y][BACKGROUND_RES_X];
