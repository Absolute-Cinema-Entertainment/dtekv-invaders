#pragma once

#include <stdint.h>

uint32_t jitter_tile_pos(const uint8_t tile_x, const uint8_t tile_y);
int16_t jitter(const uint32_t hashed_tick_count, const uint32_t tile_pos);
void clean_jitter_traces(const uint32_t tile_pos, const uint16_t origin_pixel_y,
                         const uint16_t origin_word_x,
                         volatile uint32_t *back_buf);
