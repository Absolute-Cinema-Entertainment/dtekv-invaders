#pragma once

#include <stdint.h>

void tick();
void damage_player();

extern uint32_t tick_count;
extern uint32_t hashed_tick_count;
extern uint32_t last_hashed_tick_count;
