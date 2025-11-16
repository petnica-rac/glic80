#pragma once



#include "pico/stdlib.h"

// serial
void check_receive();
void do_receive();

// button
void check_button();
void disable_double_button();
void enable_double_button();