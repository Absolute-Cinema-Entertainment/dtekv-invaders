#pragma once

#include "map.h"

#include <stdint.h>

void spawn_entities(uint8_t chance, Map *new_map);
void spawn_player_projectiles(Map *new_map);
void spawn_enemy_projectiles(Map *new_map);
