#pragma once


#include "pico/stdlib.h"

void give_display();
void take_display();

void write_display(uint8_t row, uint8_t column, bool inverse, bool clear, char *message);
void clear_display();

void display_init();
void multicore_z80_display_worker_init();
void timer_resume_z80_display_irq();
void timer_pause_z80_display_irq();

void vram_reset_counters();
void shift_register_mode(uint8_t mode);
void next_address();
void send_oled_data(uint8_t byte);
