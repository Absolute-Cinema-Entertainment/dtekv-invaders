// Helper items for interacting with the DTEK-V board.

#include "dtek-v.h"

#include <stdint.h>

// Memory map addresses.
volatile uint32_t *dtekv_timer = (uint32_t *)0x04000020;
volatile uint32_t *dtekv_switches = (uint32_t *)0x04000010;
volatile uint32_t *dtekv_button = (uint32_t *)0x040000d0;

volatile uint32_t *dtekv_vga_ctl = (uint32_t *)0x04000100;
volatile uint32_t *dtekv_vga_buf = (uint32_t *)0x08000000;

// Toggle DTEK-V LEDs to match the 10 least significant bits of `led_mask`.
void set_leds(const uint16_t led_mask) {
  volatile uint16_t *leds = (uint16_t *)0x04000000;

  const uint16_t mask = led_mask & (uint16_t)0x3ff; // Mask out bits after 0-9.

  *leds = mask;
}

// Set DTEK-V 7-segment display of index `display_number`
// to show the Arabic numeral of `value`.
//
// `display_number` must be in the range [0, 5].
//
// `value` must be in the range [0, 9] for a numeral to be shown.
// All other values clear the display.
static void set_single_display(const uint8_t display_number,
                               const uint8_t value) {
  volatile uint8_t *segm7 =
      ((uint8_t *)0x04000050) + (display_number * (uint8_t)0x10);

  switch (value) {
  case 0:
    *segm7 = 0b01000000;
    break;
  case 1:
    *segm7 = 0b01111001;
    break;
  case 2:
    *segm7 = 0b00100100;
    break;
  case 3:
    *segm7 = 0b00110000;
    break;
  case 4:
    *segm7 = 0b00011001;
    break;
  case 5:
    *segm7 = 0b00010010;
    break;
  case 6:
    *segm7 = 0b00000010;
    break;
  case 7:
    *segm7 = 0b01111000;
    break;
  case 8:
    *segm7 = 0b00000000;
    break;
  case 9:
    *segm7 = 0b00010000;
    break;
  default:
    *segm7 = 0b11111111;
    break;
  }
}

// Displays the digits in the `number` on the DTEK-V 7-segment display.
// `number` must not be greater than 999 999.
void display(uint32_t number) {
  uint32_t dividor = 100000;
  uint8_t is_start = 1;

  for (uint8_t i = 0; i < 6; i++) {
    uint32_t remainder = number / dividor;
    number -= remainder * dividor;
    dividor /= 10;

    // Clear the display if it's just leading zeros.
    if (remainder == 0 && is_start == 1) {
      remainder = -1;
    }

    if (is_start == 1 && remainder != -1) {
      is_start = 0;
    }

    set_single_display(5 - i, (uint8_t)remainder);
  }
}

// Get the values of the DTEK-V toggle switches as a bitmask.
// All bits after 0-9 are zero.
uint16_t get_sw() {
  return *((uint16_t *)dtekv_switches) &
         (uint16_t)0x3ff; // Mask out bits after 0-9.
}

// Get the state of the second push-button on the DTEK-V.
// `true` when pressed, `false` otherwise.
bool get_btn() {
  // Mask to just the first bit.
  return (*((uint8_t *)dtekv_button) & (uint8_t)1) == (uint8_t)1;
}
