#include "map.h"
#include "main.h"
#include "tick.h"

#include <stdint.h>

// Empty map tile.
const Entity nothing = {NONE, STILL, 0};

// Current scene.
Scene curr_scene;

// Current game map.
Map map;

// Current player ship cooldowns
// until they can be used again (in ticks).
uint8_t player_cooldowns[MAP_WIDTH];

// Current player ship health points.
uint8_t ships_health[MAP_WIDTH];

// Current player health.
int8_t player_health;

// Seconds remaining of active powerup.
// If 0, no powerup is active.
uint8_t powerup_time;

uint32_t tot_kills;
uint32_t tot_powerups;
uint32_t tot_damage;
uint32_t tot_ships_dead;
uint32_t seconds_survived;

// Update the lowest row of the map to match the current state of the switches,
// `switch_state` (returned by `get_sw`).
void update_player_ships(const uint16_t switch_state) {
  for (uint8_t x = 0; x < (uint8_t)MAP_WIDTH; x++) {
    Entity *old_entity = &(map[MAP_HEIGHT - 1][x]);

    const Entity player = {PLAYER, STILL, (int8_t)ships_health[x]};
    Entity new_entity =
        ((switch_state >> ((uint8_t)(MAP_WIDTH - 1) - x)) & (uint8_t)1)
            ? player
            : nothing; // We have to check the switches in reverse order to
                       // match the coordinate system origin of the map (the
                       // switch with the most significant bit is at the lowest
                       // X coordinate).

    if (new_entity.kind == PLAYER) {
      switch (old_entity->kind) {
      case METEORITE:
      case FALLING_INVADER:
      case RANDOM_INVADER:
      case PROJECTILE: {
        if (ships_health[x] < 1 && old_entity->kind != PROJECTILE) {
          damage_player();
        } else if (powerup_time < 1) {
          ships_health[x] -= old_entity->health;
          new_entity.health -= old_entity->health;
          tot_damage += old_entity->health;

          if (new_entity.health < 1) {
            ships_health[x] = 0;
            new_entity.health = 0;
            player_cooldowns[x] = DEATH_TICKS;
            tot_ships_dead += 1;
          }
        }

        break;
      }
      case POWERUP: {
        powerup_time = POWERUP_DURATION;
        tot_powerups += 1;
        break;
      }
      default:
        break;
      }
    }

    *old_entity = new_entity;
  }
}

// Reset all game-related state
// and set `curr_scene` to `START`.
void reset_game() {
  curr_scene = START;

  player_health = PLAYER_HEALTH;
  powerup_time = 0;

  // Reset score counters.
  tot_damage = 0;
  tot_kills = 0;
  tot_powerups = 0;
  tot_ships_dead = 0;
  seconds_survived = 0;

  // Initialize to no entities being present.
  for (uint8_t y = 0; y < MAP_HEIGHT; y++) {
    for (uint8_t x = 0; x < MAP_WIDTH; x++) {
      map[y][x] = nothing;
    }
  }

  // Reset player ship data.
  for (uint8_t i = 0; i < MAP_WIDTH; i++) {
    player_cooldowns[i] = 0;
    ships_health[i] = SHIP_HEALTH;
  }

  update_player_ships(switch_state);
}
