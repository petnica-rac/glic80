#include <stdio.h>

#include "pico/stdlib.h"

#include "defs.h"

extern int bank_id;                                 // main.c   
extern struct bank_metadata read_bank_metadata();   // menu.c
extern void clear_display();                        // display.c                                              // display.c
extern void write_display(uint8_t row, uint8_t column, bool inverse, bool clear, char *message); // display.c

int selected_bank;

void _show_bank_selection() {
    struct bank_metadata bm = read_bank_metadata();
    clear_display();
    for (uint8_t row = 0; row < 16; row++) {
        write_display(row, 0, row == selected_bank, true, (char *)bm.names[row]);
    }
}

// displays bank selection menu
void show_bank_selection() {
    selected_bank = bank_id;
    _show_bank_selection();
}

void save_bank_selection() {
    bank_id = selected_bank;
}

void bank_selection_next() {
    selected_bank++;
    // refresh display
    show_bank_selection();
}
