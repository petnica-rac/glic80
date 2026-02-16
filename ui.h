#pragma once

#include <pico/stdlib.h>                // for bool type

//--------------------------------------------------------
// DEBUG

void short_screen();

void double_screen();

void long_press_screen();

//---------------------------------------------------------

void splash_screen();

void about_screen();

void main_screen();

void loading_screen();

void options_screen();

void options_next();

void verification_error();

void bank_selection_screen();

void save_bank_selection();

void bank_selection_next();

bool get_bank_selected();

void set_bank_selected(bool selected);

#define TOTAL_OPTIONS 4