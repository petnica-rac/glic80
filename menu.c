#include <stdio.h>

#include "pico/stdlib.h"
#include "defs.h"

extern bool button_released();         // input.c
extern void clear_display();                                                                     // display.c
extern void write_display(uint8_t row, uint8_t column, bool inverse, bool clear, char *message); // display.c
extern void clear_program();                                                                     // z80.c
extern uint8_t program[];                                                                        // z80.c
extern int program_len;                                                                          // z80.c
extern int bank_id;                                                                              // main.c
extern void update_bank(int bank, uint8_t * program, size_t program_len);                        // bank.c
extern void on_receive_start();                                                                  // menu_fsm.c
extern void on_receive_end();                                                                    // menu_fsm.c


int buffer_len;
char filename[17];
int ch;

// receive gets bin file data over serial. returns 0 if all OK
// it assumes that serial line is setup.
//
//     stty 115200 raw -ixon -echo -echoe -echok -onlcr ignpar -iexten -echoctl -echoke < /dev/ttyACM0
//


void check_receive() {
    ch = getchar_timeout_us(10000);
    if(ch>=0) on_receive_start();
}

void do_receive() {
    int i = 0;
    clear_program();
    while (ch >=0)
    {
        program[i++ & (TOTAL_RAM_LEN-1)] = ch;
        ch = getchar_timeout_us(1000000); // 1000 ms
    }
    program_len = i;

    update_bank(bank_id, program, program_len);

    printf("Got program");
    for (int i = 0; i < program_len; i++)
    {
        if (!(i & 0x0f))
        {
            printf("\n");
        }
        printf("%2.2X ", program[i & (TOTAL_RAM_LEN-1)]);
    }
    printf("\n");
    on_receive_end();
    return;
}


