// Written by both students about 50/50.

#pragma once

#include <stdint.h>

// Map size in tiles/slots.
#define MAP_WIDTH 10
#define MAP_HEIGHT 11

// Number of entity kinds that can spawn.
#define SPAWNABLE_ENTITY_COUNT 5

// Number or variants in `Direction`.
#define DIRECTIONS 9

// Number of seconds a player ship is dead for before respawning.
#define DEATH_TICKS 4

// Maximum health of the player.
#define PLAYER_HEALTH 5

// Powerup duration in seconds.
#define POWERUP_DURATION 5

// Max entity healths.
#define SHIP_HEALTH 3
#define RANDOM_HEALTH 2
#define RANGED_HEALTH 5
#define FALLING_HEALTH 3
#define METEORITE_HEALTH 3
#define POWERUP_HEALTH 1

typedef enum EntityKind : uint8_t {
  NONE,
  PLAYER,
  PROJECTILE,
  RANDOM_INVADER,
  RANGED_INVADER,
  FALLING_INVADER,
  METEORITE,
  POWERUP,
} EntityKind;

typedef enum Direction : uint8_t {
  UP,
  UP_RIGHT,
  RIGHT,
  RIGHT_DOWN,
  DOWN,
  DOWN_LEFT,
  LEFT,
  LEFT_UP,
  STILL,
} Direction;

typedef enum Scene : uint8_t { GAME, GAME_OVER, START, PAUSE, WIN } Scene;

typedef struct __attribute__((aligned(2))) Pos {
  int8_t x;
  int8_t y;
} Pos;

// An entity in the game.
typedef struct __attribute__((aligned(4))) Entity {
  EntityKind kind;
  Direction direction;
  int8_t health;
} Entity;

// A map possibly containing entities.
//
// Coordinate system origin is in the top left corner.
typedef Entity Map[MAP_HEIGHT][MAP_WIDTH];

extern const Entity nothing;

extern Map map;
extern uint8_t player_cooldowns[MAP_WIDTH];
extern uint8_t ships_health[MAP_WIDTH];
extern Scene curr_scene;
extern int8_t player_health;
extern uint8_t powerup_time;
extern uint32_t seconds_survived;

extern uint32_t tot_kills;
extern uint32_t tot_powerups;
extern uint32_t tot_damage;
extern uint32_t tot_ships_dead;

void reset_game();
void update_player_ships(const uint16_t switch_state);
