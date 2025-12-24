#include "input.h"

#include <stdio.h>
#include <string.h>
#include "defs.h"
#include "menu_fsm.h"
#include "z80.h"
#include "bank.h"
#include "pico/stdlib.h"
//#include "ui.h"

int ch;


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
        set_program_byte(i++ & (TOTAL_RAM_LEN-1), ch);
        ch = getchar_timeout_us(1000000); // 1000 ms
    }
    set_program_length(i);

    // update_bank(get_bank_id());

    printf("Got program");
    for (int i = 0; i < get_program_length(); i++)
    {
        if (!(i & 0x0f))
        {
            printf("\n");
        }
        printf("%2.2X ", get_program_byte(i & (TOTAL_RAM_LEN-1)));
    }
    printf("\n");
    return on_receive_end();
}


//#define BUTTON_PIN 15
#define DEBOUNCE_US   30000     // 30 ms
#define LONG_PRESS_US 700000    // 700 ms
#define DOUBLE_GAP_US 400000    // 400 ms between presses

typedef enum {
    BTN_NONE,
    BTN_SHORT,
    BTN_LONG,
    BTN_DOUBLE
} button_event_t;

typedef struct {
    bool last_state;
    bool pressed;
    uint64_t last_change;
    uint64_t press_time;
    uint64_t last_release;
    bool waiting_double;
    bool double_disabled;
    bool long_event_happened;  // track early long press event trigger
} button_t;

static button_t btn = {0};

button_event_t button_update() {
    bool state = !(sio_hw->gpio_in & PIN_KEYRUN_MASK);  // active low
    uint64_t now = time_us_64();
    button_event_t event = BTN_NONE;

    // Debounce
    if (state != btn.last_state) {
        btn.last_change = now;
        btn.last_state = state;
    }

    if ((now - btn.last_change) > DEBOUNCE_US) {
        if (!btn.long_event_happened && state && btn.pressed) {  // detect long press
            // Button still pressed
            // Check for long press
            if ((now - btn.press_time) >= LONG_PRESS_US) {
                event = BTN_LONG;
                btn.pressed = true;
                btn.waiting_double = false;
                btn.long_event_happened = true;
            }
        } else if (!btn.long_event_happened && state && !btn.pressed) { // ignore if long press happened but not released yet
            // Button just pressed
            btn.pressed = true;
            btn.press_time = now;
        } else if (!state && btn.pressed) {
            // Button just released
            btn.pressed = false;
            uint64_t press_duration = now - btn.press_time;

            if (btn.long_event_happened) {  // allow normal operation after long press release
                // Long press already reported
                btn.long_event_happened = false;
                return BTN_NONE;
            } else
            /*if (press_duration >= LONG_PRESS_US) { // commenting out as long press is now recognized as soon as it happens
                // event = BTN_LONG;
                // btn.waiting_double = false;
            } else*/ {
                // Candidate for short or double
                if (btn.waiting_double && (now - btn.last_release < DOUBLE_GAP_US && !btn.double_disabled)) {
                    event = BTN_DOUBLE;
                    btn.waiting_double = false;
                } else {
                    btn.waiting_double = true;
                    btn.last_release = now;
                }
            }
        }
    }

    // Timeout waiting for a second press → short press confirmed
    if (btn.waiting_double && (now - btn.last_release >= DOUBLE_GAP_US || btn.double_disabled)) {
        event = BTN_SHORT;
        btn.waiting_double = false;
    }

    return event;
}

void check_button() {
    button_event_t ev = button_update();
    switch (ev) {
        case BTN_SHORT:  on_short_press(); /*printf("Short press\n"); short_screen();*/    break;
        case BTN_LONG:   on_long_press(); /*printf("Long press\n"); long_press_screen();*/ break;
        case BTN_DOUBLE: on_double_press(); /*printf("Double press\n"); double_screen();*/ break;
        default: break;
    }
}

void disable_double_button() {
    btn.double_disabled = true;
}

void enable_double_button() {
    btn.double_disabled = false;
}