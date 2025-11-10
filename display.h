#pragma once


#include "pico/stdlib.h"

void give_display();
void take_display();

void write_display(uint8_t row, uint8_t column, bool inverse, bool clear, char *message);
void clear_display();

void display_init();