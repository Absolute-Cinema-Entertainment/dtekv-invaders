#pragma once

#include <stdint.h>

// Disable features unsupported in the DTEK-V Emulator.
// #define EMULATED

#ifndef EMULATED
// Enable the profiling mode.
// #define PROFILE
#endif

// Print a message every time frametime is
// limited by render performance rather than VGA DMA swap.
// #define DEBUG_RENDER_LIMITED

extern uint16_t switch_state;

void handle_interrupt(const uint32_t cause);
