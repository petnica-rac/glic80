#include <stdio.h>

#include "pico/stdlib.h"
#include "defs.h"

extern void clear_display();                                                                     // display.c
extern void write_display(uint8_t row, uint8_t column, bool inverse, bool clear, char *message); // display.c
extern void clear_program();                                                                     // z80.c
extern uint8_t program[];                                                                        // z80.c
extern int program_len;                                                                          // z80.c
extern int bank_id;                                                                              // main.c
extern void update_bank(int bank, uint8_t * program, size_t program_len);                        // bank.c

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

button_event_t get_button_event(void)
{
    const uint32_t TIMEOUT_MS = 200;
    static int press_count = 0;
    static uint32_t start_press_time = 0;

    uint32_t current_time = to_ms_since_boot(get_absolute_time());
    uint32_t elapsed_time = current_time - start_press_time;

    if (press_count == 1 && elapsed_time > TIMEOUT_MS)
    {
        press_count = 0;
        return BUTTON_SHORT;
    }

    bool is_released = run_button();
    if(!is_released)
    {
        return BUTTON_NONE;
    }

    if (press_count == 0)
    {
        press_count = 1;
        start_press_time = current_time;
        return BUTTON_NONE;
    }

    if (press_count == 1 && elapsed_time <= TIMEOUT_MS)
    {
        press_count = 0;
        return BUTTON_DOUBLE;
    }

    return BUTTON_NONE;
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
        if (/*program_len > 0 && */run_button())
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

void print_loading_screen()
{
    clear_display();
    write_display(7, 0, false, false, "LOADING CODE...");
}

void print_credits_screen()
{
    clear_display();
    write_display(0, 0, false, false, "GLIsin");
    write_display(1, 3, false, false, "Caki");
}

uint8_t options_state = 0;

void print_options_screen()
{
    clear_display();
    write_display(0, 0, (options_state == 0), false, "Save code");
    write_display(2, 0, (options_state == 1), false, "Delete bank");
    write_display(4, 0, (options_state == 2), false, "Delete all banks");
    write_display(15, 0, (options_state == 3), false, "Exit");
}

void options_next()
{
    options_state = (options_state + 1) % 4;
}

void splash_screen()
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

void home_screen()
{
    write_display(0, 0, false, false, "HOME SCREEN");
}

void double_screen()
{
    write_display(0, 0, false, false, "DOUBLE PRESSED");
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
