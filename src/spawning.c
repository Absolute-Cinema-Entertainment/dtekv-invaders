#include "spawning.h"
#include "map.h"
#include "rand.h"
#include "tick.h"

#include <stdint.h>

// Randomly spawn entities on the top row of the map
// with a (1 / `chance`) chance in every empty slot.
void spawn_entities(const uint8_t chance, Map *new_map) {
  for (uint32_t i = 0; i < MAP_WIDTH; i++) {
    const uint32_t rng = pcg_1(i + hashed_tick_count);
    const uint32_t spawn_rng = rng >> 16U;
    const uint32_t kind_rng = rng & (uint32_t)0xfff;
    const uint32_t dir_rng = rng >> 24U;

    if ((*new_map)[0][i].kind == NONE && ((spawn_rng % chance) == 0)) {
      EntityKind kind;
      Direction direction;
      uint8_t health;
      uint16_t kind_chance = kind_rng % 100;

      // Construct non-uniform spawning probabilities.
      if (kind_chance > 75) {
        kind = FALLING_INVADER;
      } else if (kind_chance > 50) {
        kind = METEORITE;
      } else if (kind_chance > 25) {
        kind = RANDOM_INVADER;
      } else if (kind_chance > 10) {
        kind = POWERUP;
      } else {
        kind = RANGED_INVADER;
      }

      switch (kind) {
      case RANDOM_INVADER: {
        direction = (dir_rng % DIRECTIONS);
        health = RANDOM_HEALTH;
        break;
      }

      case RANGED_INVADER: {
        if (i == MAP_WIDTH - 1) {
          direction = LEFT;
        } else if (i == (uint32_t)0 || dir_rng & (uint32_t)1) {
          direction = RIGHT;
        } else {
          direction = LEFT;
        }

        health = RANGED_HEALTH;
        break;
      }

      case FALLING_INVADER: {
        direction = DOWN;
        health = FALLING_HEALTH;
        break;
      }

      case METEORITE: {
        direction = DOWN;
        health = METEORITE_HEALTH;
        break;
      }

      case POWERUP: {
        direction = DOWN;
        health = POWERUP_HEALTH;
        break;
      }

      default:
        continue;
      }

      const Entity new_invader = {kind, direction, (int8_t)health};
      (*new_map)[0][i] = new_invader;
    }
  }
}

// Spawn player projectiles at all player ships that are able to fire.
void spawn_player_projectiles(Map *new_map) {
  const Entity player_projectile = {PROJECTILE, UP, 1};

  for (uint8_t x = 0; x < (uint8_t)MAP_WIDTH; x++) {
    const Entity entity = (*new_map)[MAP_HEIGHT - 1][x];
    if (entity.kind != PLAYER || entity.health < 1) {
      continue; // Only spawn projectiles from active ships.
    }

    if ((*new_map)[MAP_HEIGHT - 2][x].kind != NONE) {
      continue; // Don't spawn projectiles inside other entities.
    }

    (*new_map)[MAP_HEIGHT - 2][x] = player_projectile;
  }
}

// Spawn enemy projectiles at all enemies that are able to fire.
void spawn_enemy_projectiles(Map *new_map) {
  const Entity enemy_projectile = {PROJECTILE, DOWN, 1};

  for (uint8_t y = 0; y < (uint8_t)(MAP_HEIGHT - 2); y++) {
    for (uint8_t x = 0; x < (uint8_t)MAP_WIDTH; x++) {
      const Entity entity = (*new_map)[y][x];

      switch (entity.kind) {
      case RANDOM_INVADER:
      case RANGED_INVADER: {
        if ((*new_map)[y + 1][x].kind != NONE) {
          continue; // Don't spawn projectiles inside other entities.
        }

        (*new_map)[y + 1][x] = enemy_projectile;
        break;
      }
      default:
        continue;
      }
    }
  }
}
