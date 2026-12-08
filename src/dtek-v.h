#pragma once

#include <stdbool.h>
#include <stdint.h>

void set_leds(const uint16_t led_mask);
void display(uint32_t number);
uint16_t get_sw();
bool get_btn();

extern volatile uint32_t *dtekv_timer;
extern volatile uint32_t *dtekv_switches;
extern volatile uint32_t *dtekv_button;

extern volatile uint32_t *dtekv_vga_ctl;
extern volatile uint32_t *dtekv_vga_buf;
