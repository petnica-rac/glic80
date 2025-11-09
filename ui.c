#include <stdio.h>

#include "pico/stdlib.h"
#include "defs.h"

#include "pico/stdlib.h"
#include "hardware/flash.h"
#include "pico/flash.h"
#include "hardware/sync.h"
#include <string.h>

extern void clear_display();                                                                     // display.c
extern void write_display(uint8_t row, uint8_t column, bool inverse, bool clear, char *message); // display.c

void print_splash_screen()
{
    write_display(0,  0, false, false, "YYMMDDHHMM \x17\x20\x20\x17\x20");
    write_display(1,  0, false, false, "\x20\x20\x20\x20\x20\x20\x20\x20\x20\x20\x20\x20\x17\x17\x20\x20");
    write_display(2,  0, false, false, "\x20\x20\x20\x20\x20\x20\x20\x20\x20\x20\x20\x20\x20\x20\x20\x20");
    write_display(3,  0, false, false, "\x17\x17\x17\x17\x20\x17\x20\x20\x20\x17\x20\x17\x17\x17\x17\x20");
    write_display(4,  0, false, false, "\x17\x20\x20\x20\x20\x17\x20\x20\x20\x17\x20\x17\x20\x20\x17\x20");
    write_display(5,  0, false, false, "\x17\x20\x17\x17\x20\x17\x20\x20\x20\x17\x20\x17\x20\x20\x20\x20");
    write_display(6,  0, false, false, "\x17\x20\x20\x17\x20\x17\x20\x20\x20\x17\x20\x17\x20\x20\x17\x20");
    write_display(7,  0, false, false, "\x17\x17\x17\x17\x20\x17\x17\x17\x20\x17\x20\x17\x17\x17\x17\x20");
    write_display(8,  0, false, false, "\x20\x20\x20\x20\x20\x20\x20\x20\x20\x20\x20\x20\x20\x20\x20\x20");
    write_display(9,  0, false, false, "\x20\x20\x20\x17\x17\x17\x17\x20\x17\x17\x17\x17\x20\x20\x20\x20");
    write_display(10, 0, false, false, "\x20\x20\x20\x17\x20\x20\x17\x20\x17\x20\x20\x17\x20\x20\x20\x20");
    write_display(11, 0, false, false, "\x20\x20\x20\x17\x17\x17\x17\x20\x17\x20\x20\x17\x20\x20\x20\x20");
    write_display(12, 0, false, false, "\x20\x20\x20\x17\x20\x20\x17\x20\x17\x20\x20\x17\x20\x20\x20\x20");
    write_display(13, 0, false, false, "\x20\x20\x20\x17\x17\x17\x17\x20\x17\x17\x17\x17\x20\x20\x20\x20");
    write_display(14, 0, false, false, "\x20\x20\x20\x20\x20\x20\x20\x20\x20\x20\x20\x20\x20\x20\x20\x20");

    write_display(15, 0, false, false, "PUSH ");
    write_display(15, 5, true, false, "X");
    write_display(15, 7, false, false, "TO START ");
}

void print_credits_screen()
{
    clear_display();
    write_display(0, 0, false, false, "GLIsin");
    write_display(1, 3, false, false, "Caki");
}

void print_main_screen()
{

}

void print_loading_screen()
{
    clear_display();
    write_display(7, 0, false, false, "LOADING CODE...");
}

uint8_t options_state = 0;

void _print_options_screen()
{
    clear_display();
    write_display(0, 0, (options_state == 0), false, "Save code");
    write_display(2, 0, (options_state == 1), false, "Delete bank");
    write_display(4, 0, (options_state == 2), false, "Delete all banks");
    write_display(15, 0, (options_state == 3), false, "Exit");
}

void print_options_screen()
{
    options_state = 0;
    _print_options_screen();
}

void options_next()
{
    options_state = (options_state + 1) % 4;
    _print_options_screen();
}