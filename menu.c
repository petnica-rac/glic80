#include <stdio.h>

#include "pico/stdlib.h"
#include "defs.h"

extern void clear_display();                                                                     // display.c
extern void write_display(uint8_t row, uint8_t column, bool inverse, bool clear, char *message); // display.c
extern void clear_program();                                                                     // z80.c
extern uint8_t program[];                                                                        // z80.c
extern int program_len;                                                                          // z80.c

int buffer_len;
char filename[17];

// run_button returns true when RUN button is released
bool run_button()
{
    static bool prev;
    bool button_state;

    // if new button state remains same troughout loop run, the state change is confirmed!
    for (int cnt = 0; cnt < DEBOUNCE_COUNT; cnt++)
    {
        button_state = !(sio_hw->gpio_in & PIN_KEYRUN_MASK);
        if (prev == button_state)
        {
            return false;
        }
    }
    prev = button_state;
    return !prev;
}

// receive gets bin file data over serial. returns 0 if all OK
// it assumes that serial line is setup.
//
//     stty 115200 raw -ixon -echo -echoe -echok -onlcr ignpar -iexten -echoctl -echoke < /dev/ttyACM0
//
int receive()
{
    int i = 0;
    int ch;

    printf("receive: program_len %d\n", program_len);
    //
    while (1) // wait for the first byte
    {
        ch = getchar_timeout_us(10000); // 10 ms
        if (ch >= 0) // got first char
        {
            break;
        }
        // timeout
        if (program_len > 0 && run_button())
        {
            return 0;
        }
    }
    clear_program();
    while (ch >=0)
    {
        program[i++ & (TOTAL_RAM_LEN-1)] = ch;
        ch = getchar_timeout_us(1000000); // 1000 ms
    }
    program_len = i;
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
    return 0;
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

// menu presents a menu
void menu()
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
    if (receive())
    {
        write_display(row++, 0, false, true, "Error!");
        write_display(row++, 0, false, true, "Push RESET");
        write_display(row++, 0, false, true, "and retry.");
        while (1)
            ;
    }
}
