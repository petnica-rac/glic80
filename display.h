#pragma once


#include "pico/stdlib.h"

void write_display(uint8_t row, uint8_t column, bool inverse, bool clear, char *message);
void write_display_code(uint8_t row, uint8_t column, bool inverse, uint8_t code);
void clear_display();

void display_init();
void __no_inline_not_in_flash_func(display_z80_vram)();

void vram_reset_counters();
void shift_register_mode(uint8_t mode);
void next_address();
void send_oled_data(uint8_t byte);

