#pragma once

#include "pico/stdlib.h"

#define TOTAL_BANKS 16
#define BANK_NAME_MAX_LEN 16

#define TOTAL_FLASH_SIZE 0x200000
#define BANK_SIZE 0x8000
#define BANK_METADATA_SIZE FLASH_SECTOR_SIZE

#define EMPTY_BANK_STRING "<Empty>         "
#define NO_NAME_BANK_STRING "<No name>       "
#define BANK_METADATA_VALIDITY_FLAG 0xEFBEADDEDECAFBAEULL

struct __attribute__((packed)) bank_metadata {
    char names[TOTAL_BANKS][BANK_NAME_MAX_LEN + 1];     // +1 for null terminator
    uint16_t size[TOTAL_BANKS];
    uint64_t dirty;
};

struct bank_metadata read_bank_metadata();

void load_bank(int bank);

void update_bank(int bank);
void save_code_to_current_bank();

void delete_bank(int bank);
void delete_current_bank();
void delete_all_banks();

void clear_program();

int get_bank_id();
void set_bank_id(int bank_id);
bool get_bank_selected();
void set_bank_selected(bool selected);
int get_program_length();
void set_program_length(int length);
uint8_t get_program_byte(size_t index);
void set_program_byte(size_t index, uint8_t data);
void read_program_name(uint8_t* name_buffer);