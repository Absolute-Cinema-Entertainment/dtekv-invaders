// VGA-related code.

#include "vga.h"

#include "../dtek-v.h"
#include "render.h"

#include <stdbool.h>
#include <stdint.h>

// Index of the current backbuffer, toggled every frame.
bool back_buf_index = false;

// Get the address to the current backbuffer.
volatile uint32_t *get_back_buf() {
  return dtekv_vga_buf + (VGA_WORDS * (uint32_t)back_buf_index);
}

// Get whether the VGA DMA controller is currently doing a swap to the screen.
bool vga_swapping() { return (dtekv_vga_ctl[3] & (uint32_t)1) == 1U; }

// Trigger the VGA DMA controller to do a swap to the screen.
void vga_trigger_swap() { dtekv_vga_ctl[0] = 0; }

// Enable the VGA DMA controller and render+swap the first frame.
void setup_vga() {
  dtekv_vga_ctl[3] = 0b100; // Enable VGA DMA controller.

  // Render the first frame.
  //
  // The background will be cleared
  // since `rendered_background` is initialized to 0.
  render_scene();

  vga_trigger_swap();
}
