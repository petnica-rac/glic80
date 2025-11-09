#include <stdio.h>

#include "pico/stdlib.h"
#include "defs.h"

#include "pico/stdlib.h"
#include "hardware/flash.h"
#include "pico/flash.h"
#include "hardware/sync.h"
#include <string.h>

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
button_event_t poll_button_event(bool check_double_press, uint32_t timeout_ms)
{
    static uint32_t press_count = 0;
    static button_state_t state = NONE;
    static uint32_t start_time = 0;

    uint32_t current_time = to_ms_since_boot(get_absolute_time());
    uint32_t elapsed_time = current_time - start_time;

    if (state == NONE)
    {
        if (!button_pressed())
            return BUTTON_NONE;

        state = PRESSED;
        press_count = 0;
        start_time = current_time;
        return BUTTON_NONE;
    }

    if (state == RELEASED && button_pressed())
    {
        if (check_double_press)
        {
            state = NONE;
            return BUTTON_DOUBLE;
        }
    }

    if (state == PRESSED && button_released())
    {
        if(check_double_press)
        {
            state = RELEASED;
            press_count++;
            return BUTTON_NONE;
        }

        if (elapsed_time < timeout_ms)
        {
            state = NONE;
            return BUTTON_SHORT;
        }
        else
        {
            state = NONE;
            return BUTTON_LONG;
        }
    }

    if (elapsed_time >= timeout_ms)
    {
        state = NONE;
        return BUTTON_LONG;
    }

    return BUTTON_NONE;
}

// detect short and long button presses
button_event_t poll_button_shortlong(void)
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
        return BUTTON_NONE;
    }

    if (button_released())
    {
        is_pressed = false;
        if (elapsed_time < TIMEOUT_MS)
        {
            return BUTTON_SHORT;
        }
    }

    if (elapsed_time >= TIMEOUT_MS)
    {
        return BUTTON_LONG;
    }

    return BUTTON_NONE;
}