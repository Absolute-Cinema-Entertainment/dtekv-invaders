#include "tick.h"
#include "dtek-v.h"
#include "graphics/render.h"
#include "map.h"
#include "rand.h"
#include "score.h"
#include "spawning.h"

#include <stdint.h>

uint32_t tick_count =
    120; // Index of the current tick. Initialized by `set_first_tick` in main.
uint32_t hashed_tick_count = 0;      // `tick_count` ran through PCG.
uint32_t last_hashed_tick_count = 0; // Last tick's `hashed_tick_count`.

const static uint32_t tick_freqency = 5;

// Helper function to convert a direction to it's equivelant coordinate change.
static Pos dir_to_pos(Direction dir) {
  Pos pos = {0, 0};

  switch (dir) {
  case STILL: {
    break;
  }
  case UP: {
    pos.y = -1;
    break;
  }
  case UP_RIGHT: {
    pos.y = -1;
    pos.x = 1;
    break;
  }
  case RIGHT: {
    pos.x = 1;
    break;
  }
  case RIGHT_DOWN: {
    pos.y = 1;
    pos.x = 1;
    break;
  }
  case DOWN: {
    pos.y = 1;
    break;
  }
  case DOWN_LEFT: {
    pos.y = 1;
    pos.x = -1;
    break;
  }
  case LEFT: {
    pos.x = -1;
    break;
  }
  case LEFT_UP: {
    pos.y = -1;
    pos.x = -1;
    break;
  }
  }

  return pos;
}

// Handles the collisions between entities.
// Has three functionality groups: meteorites, projectiles and default.
// Updates entity, positions, health and handles death.
// Does not do anything with the player if `other` is the player.
static void collide(Entity *self, Entity *other, Entity new_self) {
  switch (new_self.kind) {
  case METEORITE: {
    if (other->kind != PLAYER) {
      *other = new_self;
      *self = nothing;
    }
    break;
  }
  case PROJECTILE: {
    *self = nothing;
    if (other->kind != PLAYER && other->kind != METEORITE) {
      other->health -= 1;

      if (other->health < 1) {
        *other = nothing;
        if (self->direction == UP) {
          tot_kills += 1;
        }
      }
    }

    break;
  }
  default: {
    if (other->kind == PROJECTILE) {
      new_self.health -= 1;
      if (new_self.health < 1) {
        *other = nothing;
        if (other->direction == UP) {
          tot_kills += 1;
        }
      } else {
        *other = new_self;
      }

      *self = nothing;
    } else if (other->kind != PLAYER) {
      *self = new_self;
    }
  }
  }
}

// Damages the player's main health and triggers the game over scene.
void damage_player() {
  player_health -= 1;

  if (player_health < 1) {
    curr_scene = GAME_OVER;
    rendered_background = 0;
    const uint32_t score = calculate_score();
    display(score);
  }
}

static void move_projectiles(Map *map, Map *new_map) {
  for (int8_t y = MAP_HEIGHT - 1; y >= (int8_t)0; y--) {
    for (int8_t x = MAP_WIDTH - 1; x >= (int8_t)0; x--) {
      const Entity entity = (*map)[y][x];
      const Entity new_entity = (*new_map)[y][x];

      if (entity.kind != PROJECTILE || new_entity.kind != PROJECTILE) {
        continue;
      }

      // Projectiles always move straight up or down.
      const int8_t y_change = dir_to_pos(entity.direction).y;
      const int8_t new_y = y_change + y;

      // If we are at the end of the map then just despawn the projectile.
      if (new_y >= MAP_HEIGHT || new_y < 0) {
        (*new_map)[y][x] = nothing;
        continue;
      }

      // Updates the map with the new position of the entity.
      if ((*new_map)[new_y][x].kind == NONE) {
        (*new_map)[new_y][x] = entity;
        (*new_map)[y][x] = nothing;
      } else {
        Entity *other = &((*new_map)[new_y][x]);
        Entity *self = &((*new_map)[y][x]);

        collide(self, other, entity);

        if (other->kind == PLAYER && other->health > 0 &&
            (powerup_time < (uint32_t)1)) {
          other->health -= 1;
          ships_health[x] -= 1;
          tot_damage += 1;

          *self = nothing;

          if (other->health < 1) {
            player_cooldowns[x] = DEATH_TICKS;
            tot_ships_dead += 1;
          }
        }
      }
    }
  }
}

// Updates all entities position and direction (except `PROJECTILES`).
static void move_entities(Map *map, Map *new_map) {
  for (int8_t y = MAP_HEIGHT - 1; y >= (int8_t)0; y--) {
    for (int8_t x = MAP_WIDTH - 1; x >= (int8_t)0; x--) {
      Entity entity = (*map)[y][x];

      const Entity new_entity = (*new_map)[y][x];

      if (entity.kind == NONE || new_entity.kind == NONE ||
          entity.kind == PROJECTILE) {
        continue;
      }

      if (entity.kind == new_entity.kind &&
          entity.health != new_entity.health) {
        entity.health = new_entity.health;
      }

      const uint32_t random = pcg_1((x | (y << 4U)) + hashed_tick_count);

      const Pos pos_change = dir_to_pos(entity.direction);
      const Pos new_pos = {pos_change.x + x, pos_change.y + y};

      // Sets the direction for the next tick.
      // Continues to the next tile if the current position change would move it
      // off the map.
      switch (entity.kind) {
      case RANDOM_INVADER: {
        entity.direction =
            (random >> 20U) % DIRECTIONS; // Change to a random direction.

        if (new_pos.x == MAP_WIDTH || new_pos.x < 0 || new_pos.y < 0) {
          (*new_map)[y][x] = entity;
          continue;
        }

        break;
      }
      case RANGED_INVADER: {
        if (new_pos.x == MAP_WIDTH) {
          entity.direction = LEFT;
          (*new_map)[y][x] = entity;
          continue;
        }
        if (new_pos.x < 0) {
          entity.direction = RIGHT;
          (*new_map)[y][x] = entity;
          continue;
        }

        if ((random >> (10 + x)) & 1) {
          entity.direction = LEFT;
        } else {
          entity.direction = RIGHT;
        }
        break;
      }
      case NONE:
      case PLAYER:
        continue;
      default:
        break;
      }

      // Damages player if the entity slips through.
      if (new_pos.y >= MAP_HEIGHT) {
        (*new_map)[y][x] = nothing;
        if (entity.kind != METEORITE && entity.kind != POWERUP) {
          damage_player();
        }
        continue;
      }
      if (new_pos.y == 0 && entity.direction == UP) {
        (*new_map)[y][x] = nothing;
      }

      // Updates the map with the new position of the entity.
      if ((*new_map)[new_pos.y][new_pos.x].kind == NONE) {
        (*new_map)[new_pos.y][new_pos.x] = entity;
        (*new_map)[y][x] = nothing;
      } else {
        Entity *other = &((*new_map)[new_pos.y][new_pos.x]);
        Entity *self = &((*new_map)[y][x]);

        collide(self, other, entity);

        if (other->kind == PLAYER) {
          const bool is_powerup = entity.kind == POWERUP;

          if (other->health <= 0) {
            if (!is_powerup) {
              (*new_map)[y][x] = nothing;
              damage_player();
            }
          } else {
            if (is_powerup) {
              powerup_time = POWERUP_DURATION;
              tot_powerups += 1;
            } else if (powerup_time < (uint32_t)1) {
              other->health -= self->health;
              ships_health[x] -= self->health;
              tot_damage += self->health;

              if (other->health < 1) {
                other->health = 0;
                ships_health[x] = 0;
                player_cooldowns[x] = DEATH_TICKS;
                tot_ships_dead += 1;
              }
            }

            *self = nothing;
          }
        }
      }
    }
  }
}

// The in game tick on which all game logic and changes happen on.
void tick() {
  // Update map once every second.
  if ((tick_count % tick_freqency) == (uint32_t)0) {
    if (powerup_time > (uint32_t)0) {
      powerup_time--;
    }

    // Update `player_cooldowns` (lowering each cooldown by one).
    // Make a mask to show if a ship is avaliable (through the LEDs).
    for (uint8_t x = 0; x < MAP_WIDTH; x++) {
      if (player_cooldowns[x] != 0) {
        player_cooldowns[x] -= 1;

        if (player_cooldowns[x] < 1) {
          map[MAP_HEIGHT - 1][x].health = SHIP_HEALTH;
          ships_health[x] = SHIP_HEALTH;
        }
      }
    }

    Map new_map;

    // Copy the `map` to `new_map`.
    for (uint8_t y = 0; y < (uint8_t)MAP_HEIGHT; y++) {
      for (uint8_t x = 0; x < (uint8_t)MAP_WIDTH; x++) {
        new_map[y][x] = map[y][x];
      }
    }

    move_projectiles(&map, &new_map);
    move_entities(&map, &new_map);

    // Make a bitmask with all the alive player ship (1 is alive and 0 is dead).
    // Use that mask to light the LEDs.
    uint16_t avaliable = 0b1111111111;
    for (uint8_t x = 0; x < MAP_WIDTH; x++) {
      if (player_cooldowns[x] != 0) {
        uint16_t mask = ~(1 << ((MAP_WIDTH - 1) - x));
        avaliable &= mask;
      }
    }
    set_leds(avaliable);

    uint32_t score = calculate_score();
    if (score >= 500) {
      score = 500;
      rendered_background = 0;
      curr_scene = WIN;
    }
    display(score);

    // Spawns projectiles at set tick frequencies.
    uint32_t player_proj_freq = 20;
    uint32_t enemy_proj_freq = 60;
    if (((tick_count % player_proj_freq) == (uint32_t)0)) {
      spawn_player_projectiles(&new_map);
    }
    if ((tick_count % enemy_proj_freq) == (uint32_t)0) {
      spawn_enemy_projectiles(&new_map);
    }

    uint8_t spawn_scaling = seconds_survived / 30;
    const uint8_t spawn_chance = 8;
    if (spawn_scaling >= spawn_chance) {
      spawn_scaling = 7;
    }

    spawn_entities(spawn_chance - spawn_scaling, &new_map);

    // Updates the `map` after all movement and collision calculations.
    for (uint8_t y = 0; y < (uint8_t)MAP_HEIGHT; y++) {
      for (uint8_t x = 0; x < (uint8_t)MAP_WIDTH; x++) {
        map[y][x] = new_map[y][x];
      }
    }

    seconds_survived++;
  }

  tick_count++;
  last_hashed_tick_count = hashed_tick_count;
  hashed_tick_count = pcg_1(tick_count);
}
