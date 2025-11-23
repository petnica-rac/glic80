#include "bank.h"

#include <stdio.h>
#include <string.h>

#include "defs.h"
#include "pico/stdlib.h"
#include "hardware/flash.h"
#include "pico/flash.h"

#include "display.h"


#define TOTAL_FLASH_SIZE 0x200000
#define BANK_SIZE 0x8000
#define BANK_METADATA_SIZE FLASH_SECTOR_SIZE
#define EMPTY_BANK_STRING "<Empty>         "
#define NO_NAME_BANK_STRING "<No name>       "
#define BANK_METADATA_VALIDITY_FLAG 0xEFBEADDEDECAFBAEULL

int bank_id = 0;
int get_bank_id() {return bank_id;}
void set_bank_id(int id) {bank_id=id;}

int program_len;
int get_program_length() {return program_len;}
void set_program_length(int length) {program_len = length;}

// 32 kB of ram is stored here...
uint8_t program[TOTAL_RAM_LEN];
uint8_t get_program_byte(size_t index) {return program[index];}
void set_program_byte(size_t index, uint8_t data) {program[index]=data;}

struct write_to_flash_params {
    const uint8_t *data;
    uint32_t offset;
    size_t len;
};

void __no_inline_not_in_flash_func(_write_to_flash)(void* p) {
    struct write_to_flash_params* param = (struct write_to_flash_params*)p;
    uint32_t flash_sector_start = FLASH_SECTOR_SIZE * (param->offset/FLASH_SECTOR_SIZE);
    uint32_t sector_offset = param->offset%FLASH_SECTOR_SIZE;
    size_t erase_size = FLASH_SECTOR_SIZE * ((sector_offset + param->len)/FLASH_SECTOR_SIZE + ((sector_offset + param->len)%FLASH_SECTOR_SIZE == 0 ? 0 : 1));
    //printf("_write_to_flash: erase flash from 0x%08x size %u\n", flash_sector_start, (unsigned)erase_size);
    flash_range_erase(flash_sector_start, erase_size);
    uint32_t flash_page_start = FLASH_PAGE_SIZE * (param->offset/FLASH_PAGE_SIZE);
    uint32_t page_offset = param->offset%FLASH_PAGE_SIZE;
    size_t program_size = FLASH_PAGE_SIZE * ((page_offset + param->len)/FLASH_PAGE_SIZE + ((page_offset + param->len)%FLASH_PAGE_SIZE == 0 ? 0 : 1));
    uint8_t data[program_size];
    //memset(data, 0xFF, sizeof(data));
    for(size_t i = 0; i < program_size; i++) {
        data[i] = 0xFF;
    }
    //memcpy(data+page_offset, param->data, param->len);
    for(size_t i = 0; i < param->len; i++) {
        data[page_offset + i] = param->data[i];
    }
    //printf("_write_to_flash: programming flash at 0x%08x size %u\n", flash_page_start, (unsigned)program_size);
    flash_range_program(flash_page_start, data, program_size);
}

int __no_inline_not_in_flash_func(_start_safe_write_to_flash)(const void * data, uint32_t address, size_t size) {
    struct write_to_flash_params p = {data, address, size};
    int rc = flash_safe_execute(_write_to_flash, (void*)&p, UINT32_MAX);
    return rc;
}

void write_to_flash(const void * data, uint32_t address, size_t size) {
    struct write_to_flash_params p = {data, address, size};
    timer_pause_z80_display_irq(); // strictly speaking, this is not necessary as the timer is not running at the time of writing to a bank
    int rc =_start_safe_write_to_flash(data, address, size);
    timer_resume_z80_display_irq(); // strictly speaking, this is not necessary as the timer is not running at the time of writing to a bank
    printf("flash_safe_execute returned with %d\n", rc);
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

    // if the program has a valid header, it should start with 0x18 
    if (get_program_length() > 0 && get_program_byte(0) == 0x18) {
        int offset = 2;     // offset for program name in bytes 
        int i = 0;
        while (program[i + offset] != 0 && i < BANK_NAME_MAX_LEN) { // TODO: string does not have null terminator, read jump relative address to figure out how many bytes there are
            name[i] = program[i + offset];
            i++;
        }
        // pad with spaces if name short 
        while (i < BANK_NAME_MAX_LEN) name[i++] = (uint8_t)' ';
        printf("finished reading program name\n");
        printf("read: %s\n", name);
    }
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