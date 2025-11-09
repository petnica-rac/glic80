#include <stdio.h>
#include <string.h>
#include "pico/stdlib.h"
#include "defs.h"

extern void clear_display();
extern void write_display(uint8_t row, uint8_t column, bool inverse, bool clear, char *message);
extern int program_len;
extern int bank_id;
extern struct bank_metadata read_bank_metadata();

uint8_t options_state = 0;
int selected_bank = 0;


//--------------------------------------------------------
// DEBUG

void short_screen()
{
    write_display(0, 0, false, false, "SHORT PRESSED");
}

void double_screen()
{
    write_display(0, 0, false, false, "DOUBLE PRESSED");
}

void long_press_screen()
{
    write_display(0, 0, false, false, "LONG PRESSED");
}

//---------------------------------------------------------

void splash_screen()
{
    clear_display();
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

void credits_screen()
{
    clear_display();
    write_display(0, 0, false, false, "GLIsin");
    write_display(1, 3, false, false, "Caki");
}

void main_screen()
{
    uint8_t row = 0;
    printf("Entering menu...%d\n", program_len);
    clear_display();
    write_display(row++, 0, false, false, "WAITING CODE...");
    if (program_len > 0)
    {
        row++;
        write_display(row, 0, false, true, "PUSH");
        write_display(row, 5, true, false, "X");
        write_display(row, 7, false, false, "TO RUN");

        write_display(15, 0, false, false, "2025-11-06 23:00");
    }
}

void loading_screen()
{
    clear_display();
    write_display(7, 0, false, false, "LOADING CODE...");
}

void _options_screen()
{
    clear_display();
    write_display(0, 0, (options_state == 0), false, "Save code");
    write_display(2, 0, (options_state == 1), false, "Delete bank");
    write_display(4, 0, (options_state == 2), false, "Delete all banks");
    write_display(15, 0, (options_state == 3), false, "Exit");
}

void options_screen()
{
    options_state = 0;
    _options_screen();
}

void options_next()
{
    options_state = (options_state + 1) % 4;
    _options_screen();
}

void verification_error()
{
    uint8_t row = 0;
    printf("Memory verification failed\n");
    clear_display();
    write_display(row++, 0, false, true, "Memory error!");
    write_display(row++, 0, false, true, "Push RESET");
    write_display(row++, 0, false, true, "and retry.");
    while (1)
        ;
}

void _bank_selection_screen() {
    struct bank_metadata bm = read_bank_metadata();
    clear_display();
    for (uint8_t row = 0; row < 16; row++) {
        write_display(row, 0, row == selected_bank, true, (char *)bm.names[row]);
    }
}

// displays bank selection menu
void bank_selection_screen() {
    selected_bank = bank_id;
    _bank_selection_screen();
}

void save_bank_selection() {
    bank_id = selected_bank;
}

void bank_selection_next() {
    selected_bank++;
    // refresh display
    _bank_selection_screen();
}
