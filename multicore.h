#include "pico/stdlib.h"

#include <stdio.h>

#pragma once

struct write_to_flash_params {
    const uint8_t *data;
    uint32_t offset;
    size_t len;
};


void multicore_z80_display_worker_init();
void timer_resume_z80_display_irq();
void timer_pause_z80_display_irq();

void give_display();
void take_display();

void set_flash_operation_pending();
bool is_flash_operation_finished();
void set_flash_operation_request_data(const void * data, uint32_t address, size_t size);