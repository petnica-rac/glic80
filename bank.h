#pragma once

#include "pico/stdlib.h"

struct __attribute__((packed)) bank_metadata {
    char names[16][16];
    uint16_t size[16];
    uint32_t dirty;
};


struct bank_metadata read_bank_metadata();

void load_bank(int bank);

void update_bank(int bank, uint8_t * program, size_t program_len);
void save_code_to_current_bank();

void delete_bank(int bank);
void delete_current_bank();
void delete_all_banks();

int get_bank_id();
void set_bank_id(int bank_id);