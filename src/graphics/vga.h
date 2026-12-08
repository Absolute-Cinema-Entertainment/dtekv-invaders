#pragma once

#include <stdbool.h>
#include <stdint.h>

// Resolution of the screen.
#define VGA_RES_X ((uint16_t)320)
#define VGA_RES_Y ((uint8_t)240)

// Total screen pixel count.
#define VGA_PIXELS ((uint32_t)76800)

// X-axis screen resolution in words (4 pixels).
// We write entire words at a time.
#define VGA_WORDS_X ((uint8_t)80)

// Total screen word count.
#define VGA_WORDS ((uint16_t)19200)

extern bool back_buf_index;

volatile uint32_t *get_back_buf();
bool vga_swapping();
void vga_trigger_swap();
void setup_vga();
