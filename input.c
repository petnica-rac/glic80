#include <stdio.h>

#include "pico/stdlib.h"
#include "defs.h"

#include "pico/stdlib.h"
#include "hardware/flash.h"
#include "pico/flash.h"
#include "hardware/sync.h"
#include <string.h>


extern uint8_t program[];
extern int program_len;
extern int bank_id;
extern void on_receive_start();
extern void on_receive_end();
extern void clear_program();
extern void update_bank(int bank, uint8_t * program, size_t program_len);
extern void on_short_press();
extern void on_long_press();
extern void on_double_press();

int ch;


typedef enum {
    NONE = 0,
    PRESSED,
    RELEASED
} button_state_t;

// receive gets bin file data over serial.
// it assumes that serial line is set up.
//
//     stty 115200 raw -ixon -echo -echoe -echok -onlcr ignpar -iexten -echoctl -echoke < /dev/ttyACM0
//

void check_receive() {
    ch = getchar_timeout_us(10000);
    if(ch>=0) return on_receive_start();
    else return;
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
    return on_receive_end();
}


bool button_released()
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

bool button_pressed()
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
    return prev;
}

// detect button events: short press, double press, long press
// if check_double_press is true, it will detect double presses
// otherwise, it will only detect short and long presses
void check_button(bool check_double_press, uint32_t timeout_ms)
{
    static uint32_t press_count = 0;
    static button_state_t state = NONE;
    static uint32_t start_time = 0;

    uint32_t current_time = to_ms_since_boot(get_absolute_time());
    uint32_t elapsed_time = current_time - start_time;

    if (state == NONE)
    {
        if (!button_pressed())
            return; // no button event, return control

        state = PRESSED;
        press_count = 0;
        start_time = current_time;
        return; // no button event, return control
    }

    if (state == RELEASED && button_pressed())
    {
        if (check_double_press)
        {
            state = NONE;
            return on_double_press();
        }
    }

    if (state == PRESSED && button_released())
    {
        if(check_double_press)
        {
            state = RELEASED;
            press_count++;
            return; // no button event, return control
        }

        if (elapsed_time < timeout_ms)
        {
            state = NONE;
            return on_short_press();
        }
        else
        {
            state = NONE;
            return on_long_press();
        }
    }

    if (elapsed_time >= timeout_ms)
    {
        state = NONE;
        return on_long_press();
    }

    return; // no button event, return control
}

// detect short and long button presses
void poll_button_shortlong(void)
{
    const uint32_t TIMEOUT_MS = 1000;

    static bool is_pressed = false;
    static uint32_t start_press_time = 0;

    uint32_t current_time = to_ms_since_boot(get_absolute_time());
    uint32_t elapsed_time = current_time - start_press_time;

    if (!is_pressed)
    {
        if (button_pressed())
        {
            is_pressed = true;
            start_press_time = current_time;
        }
        return; // no button event, return control
    }

    if (button_released())
    {
        is_pressed = false;
        if (elapsed_time < TIMEOUT_MS)
        {
            return on_short_press();
        }
    }

    if (elapsed_time >= TIMEOUT_MS)
    {
        return on_long_press();
    }

    return; // no button event, return control
}