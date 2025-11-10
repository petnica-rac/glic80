#pragma once



#include "pico/stdlib.h"

// serial
void check_receive();
void do_receive();

// button
void check_button(bool check_double_press, uint32_t timeout_ms);