#include "main.h"
#include "dtek-v.h"
#include "graphics/render.h"
#include "graphics/vga.h"
#include "map.h"
#include "tick.h"

#ifndef EMULATED
#include "rand.h"
#endif

#ifdef PROFILE
#include "profile.h"
#endif

#include "../lib/time4riscv/dtekv-lib.h"

#include <stdint.h>

// Start the timer and enable switch interrupts.
static void unpause() {
  dtekv_timer[1] = 0b111;           // Set ITO, CONT and START.
  dtekv_switches[2] = 0b1111111111; // Set `interruptmask` to enable
                                    // interrupts for all switches.

  switch_state = get_sw();
  update_player_ships(switch_state);
}

// Stop the timer and disable switch interrupts.
static void pause() {
  dtekv_timer[1] = 0b1011; // Set ITO, CONT and STOP.
  dtekv_switches[2] = 0b0; // Set `interruptmask` to disable
                           // interrupts for all switches.
}

// The current state of the switches, returned by `get_sw`.
uint16_t switch_state;

// Whether we have NOT already received a button input this frame
// and should ignore any more ones.
static bool button_debounce = true;

// The current state of the button, returned by `get_btn`.
static bool button_state;

// Whether no button input has ever been received.
static bool first_button_input = true;

// Set the tick counters to a random value derived from the current timer
// the first time the button is pressed.
//
// This requires that the timer is started before the button becomes pressable.
static void set_first_tick() {
  first_button_input = false;

  last_hashed_tick_count = tick_count;

#ifndef EMULATED
  dtekv_timer[4] = 67; // write to snapshot to get current counter.
  tick_count = pcg_1(dtekv_timer[4]); // Set tick count to random value
                                      // seeded by the timer snapshot.
#endif

  hashed_tick_count = tick_count;

  print("Initial tick: ");
  print_dec(tick_count);
  print("\n");
}

void handle_interrupt(const uint32_t cause) {
  switch (cause) {
  case 16: {            // Timer.
    dtekv_timer[0] = 0; // Clear TO.
    if (curr_scene == GAME) {
      tick();
    }

    break;
  }
  case 17: {               // Switches.
    dtekv_switches[3] = 0; // Clear `edgecapture`.
    const uint16_t new_state = get_sw();

    // There is no debounce here as its possible for multiple switches to be
    // flipped simontaniously. Plus the `new_state` conditional below stops the
    // unintentionally caused interrupts as testing showed that
    // the interrupt values followed the same pattern of repeating old switch
    // states followed by repeating new switch states.

    // Multiple interrupts can arrive before
    // the new state is actually readable. Ignore them.
    if (switch_state != new_state) {
      switch_state = new_state;

      update_player_ships(new_state);
    }
    break;
  }
  case 18: {             // Button.
    dtekv_button[3] = 0; // Clear `edgecapture`.

    if (button_debounce) {
      const bool new_state = get_btn();

      if (button_state != new_state) {
        button_debounce = false;
        button_state = new_state;

        if (first_button_input) {
          set_first_tick();
        }

        if (new_state) { // If the button is now pressed, switch scene.
          rendered_background = 0;

          switch (curr_scene) {
          case GAME: {
            curr_scene = PAUSE;
            pause();
            break;
          }
          case PAUSE: {
            curr_scene = GAME;
            unpause();
            break;
          }
          case GAME_OVER: {
            reset_game();
            pause();
            break;
          }
          case START: {
            curr_scene = GAME;
            unpause();

#ifdef PROFILE
            profiling = true;
#endif

            break;
          }
          case WIN: {
            print("Game -> Win\n");
            reset_game();
            pause();
            break;
          }
          }
        }
      }
    }
    break;
  }
  default:
    break;
  }
}

int main() {
  reset_game();
  setup_vga();
  set_leds(0x3FF);

  switch_state = get_sw();
  button_state = get_btn();

  // Set period (tick speed) to 1/5 seconds.
  // When modified remember to also change `tick_frequency`.
  dtekv_timer[2] = 0x8d80; // 15:0
  dtekv_timer[3] = 0x5b;   // 31:16

  dtekv_timer[0] = 0; // Clear TO.
  unpause();

  // Set `interruptmask` register to enable interrupts for the button.
  dtekv_button[2] = 0b1;

  while (vga_swapping()) {
    // Wait for initial VGA swap (triggered by `setup_vga`) to finish.
  };

  // Enable interrupts.
  {
    asm volatile("csrsi mie,16");    // Set bit for the timer interrupt.
    asm volatile("csrsi mie,17");    // Set bit for the switch interrupt.
    asm volatile("csrsi mie,18");    // Set bit for the button interrupt.
    asm volatile("csrsi mstatus,3"); // Set MIE bit.
  }

  // Start rendering. This loop will never end.
  while (true) {
    button_debounce = true;

    render_scene();
  }
}
