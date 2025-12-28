#include "bank.h"

#include <stdio.h>
#include <string.h>

#include "defs.h"
#include "pico/stdlib.h"
#include "hardware/flash.h"
#include "pico/flash.h"

#include "display.h"
#include "multicore.h"

int bank_id = 0; // ID of the currently loaded bank
int get_bank_id() {return bank_id;}
void set_bank_id(int id) {bank_id=id;}

bool bank_selected = false;
bool get_bank_selected() {return bank_selected;}
void set_bank_selected(bool selected) {bank_selected=selected;}

int program_len;
int get_program_length() {return program_len;}
void set_program_length(int length) {program_len = length;}

// 32 kB of ram is stored here...
uint8_t program[TOTAL_RAM_LEN];
uint8_t get_program_byte(size_t index) {return program[index];}
void set_program_byte(size_t index, uint8_t data) {program[index]=data;}

// Reads program name from RAM program buffer
void read_program_name(uint8_t* name_buffer) {
    if (get_program_length() > 0) {
        // if the program has a valid header, it should start with 0x18 
        if (get_program_byte(0) == 0x18) {
            int offset = 2;     // offset for program name in bytes 
            int i = 0;
            while (program[i + offset] != 0 && i < BANK_NAME_MAX_LEN) { // TODO: string does not have null terminator, read jump relative address to figure out how many bytes there are
                name_buffer[i] = program[i + offset];
                i++;
            }
            // pad with spaces if name short 
            while (i < BANK_NAME_MAX_LEN) name_buffer[i++] = (uint8_t)' ';
            printf("finished reading program name\n");
            printf("read: %s\n", name_buffer);
        }
        else {
            // no valid header, program is without a name 
            memcpy(name_buffer, NO_NAME_BANK_STRING, BANK_NAME_MAX_LEN);
        }
    }
    else {
        // ram buffer is empty 
        memcpy(name_buffer, EMPTY_BANK_STRING, BANK_NAME_MAX_LEN);
    }
}

void write_to_flash(const void * data, uint32_t address, size_t size) {
    struct write_to_flash_params p = {data, address, size};
    timer_pause_z80_display_irq(); // strictly speaking, this is not necessary as the timer is not running at the time of writing to a bank
    //int rc =_start_safe_write_to_flash(data, address, size);
    set_flash_operation_request_data(data, address, size);
    set_flash_operation_pending();
    while(is_flash_operation_finished()) sleep_ms(100); // wait for flash operation to complete
    timer_resume_z80_display_irq(); // strictly speaking, this is not necessary as the timer is not running at the time of writing to a bank
    //printf("flash_safe_execute returned with %d\n", rc);
    sleep_ms(1000); // wait a bit to ensure flash operation is synchronized
}

uint32_t get_bank_physical_address(int i) {
    hard_assert(i<TOTAL_BANKS);
    return TOTAL_FLASH_SIZE - (i+1)*BANK_SIZE;
}

inline uint32_t get_bank_metadata_physical_address() {
    return get_bank_physical_address(TOTAL_BANKS-1)-FLASH_SECTOR_SIZE;
}

void write_bank_metadata_to_flash(struct bank_metadata * bm) {
    write_to_flash(bm,get_bank_metadata_physical_address(),sizeof(struct bank_metadata));
}

struct bank_metadata create_empty_bank_metadata() {
    struct bank_metadata bm = {
        {
            EMPTY_BANK_STRING,EMPTY_BANK_STRING,
            EMPTY_BANK_STRING,EMPTY_BANK_STRING,
            EMPTY_BANK_STRING,EMPTY_BANK_STRING,
            EMPTY_BANK_STRING,EMPTY_BANK_STRING,
            EMPTY_BANK_STRING,EMPTY_BANK_STRING,
            EMPTY_BANK_STRING,EMPTY_BANK_STRING,
            EMPTY_BANK_STRING,EMPTY_BANK_STRING,
            EMPTY_BANK_STRING,EMPTY_BANK_STRING},
            {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
            BANK_METADATA_VALIDITY_FLAG
    };
    printf("creating empty bank metadata\n");
    write_bank_metadata_to_flash(&bm);
    printf("empty bank metadata created\n");
    return bm;
}

struct bank_metadata read_bank_metadata() {
    struct bank_metadata * bm = (struct bank_metadata *)(XIP_BASE + get_bank_metadata_physical_address());
    if(bm->dirty != BANK_METADATA_VALIDITY_FLAG) return create_empty_bank_metadata();
    struct bank_metadata ret;
    memcpy(&ret, bm, sizeof(ret));
    return ret;
}

const uint8_t * get_bank_read_mm(uint32_t bank_physical_address) {
    return (const uint8_t *) XIP_BASE+bank_physical_address;
}

void delete_bank(int bank) {
    hard_assert(bank<TOTAL_BANKS);
    struct bank_metadata bm = read_bank_metadata();
    bm.size[bank] = 0;
    memcpy(bm.names[bank], EMPTY_BANK_STRING, BANK_NAME_MAX_LEN);
    write_bank_metadata_to_flash(&bm);
}

void delete_all_banks() {
    struct bank_metadata bm = create_empty_bank_metadata();
    write_bank_metadata_to_flash(&bm);
}

void update_bank(int bank) {
    printf("updating bank: %d\n", bank);
    hard_assert(bank<TOTAL_BANKS);
    struct bank_metadata bm = read_bank_metadata();
    memset(bm.names[bank], ' ', BANK_NAME_MAX_LEN);
    uint8_t name[BANK_NAME_MAX_LEN + 1] = NO_NAME_BANK_STRING;
    read_program_name(name);
    memcpy(bm.names[bank], name, BANK_NAME_MAX_LEN + 1);
    bm.size[bank] = program_len;
    printf("program length: %d\nwriting metadata\n", program_len);
    write_bank_metadata_to_flash(&bm);
    printf("writing bank to flash\n");
    write_to_flash(program,get_bank_physical_address(bank),program_len);
    printf("bank updated\n");
    //const uint8_t * al = get_bank_read_mm(get_bank_physical_address(bank));
    //struct bank_metadata sk = read_bank_metadata();
    //printf("`bank %d\n`%x %x %x | %c %c %c | %d`\n", bank, al[0], al[1], al[2], sk.names[bank][0], sk.names[bank][1], sk.names[bank][2], sk.size[bank]);
}

void load_bank(int bank) {
    hard_assert(bank<TOTAL_BANKS);
    const uint8_t * bank_memory = get_bank_read_mm(get_bank_physical_address(bank));
    struct bank_metadata m = read_bank_metadata();
    program_len = m.size[bank];
    memcpy(program, bank_memory, program_len);
}

void save_code_to_current_bank() {
    update_bank(bank_id);
}

void delete_current_bank() {
    delete_bank(bank_id);
}

void clear_program()
{
    for (int i = 0; i < TOTAL_RAM_LEN; i++)
    {
        program[i] = 0x00;
    }
    program_len = 0;
}