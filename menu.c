#include <stdio.h>

#include "pico/stdlib.h"
#include "defs.h"

#include "pico/stdlib.h"
#include "hardware/flash.h"
#include "pico/flash.h"
#include "hardware/sync.h"
#include <string.h>

#define TOTAL_FLASH_SIZE 0x200000
#define BANK_SIZE 0x8000
#define TOTAL_BANKS 16
#define BANK_METADATA_SIZE FLASH_SECTOR_SIZE
#define EMPTY_BANK_STRING "<Empty>         "
#define NO_NAME_BANK_STRING "<No name>       "

extern void clear_display();                                                                     // display.c
extern void write_display(uint8_t row, uint8_t column, bool inverse, bool clear, char *message); // display.c
extern void clear_program();                                                                     // z80.c
extern uint8_t program[];                                                                        // z80.c
extern int program_len;                                                                          // z80.c
extern int bank_id;                                                                              // main.c

int buffer_len;
char filename[17];

struct write_to_flash_params {
    const uint8_t *data;
    uint32_t offset;
    size_t len;
};

void __no_inline_not_in_flash_func(_write_to_flash)(void* p) {
    struct write_to_flash_params* param = (struct write_to_flash_params*)p;
    uint32_t ints = save_and_disable_interrupts();
    uint32_t flash_sector_start = FLASH_SECTOR_SIZE * (param->offset/FLASH_SECTOR_SIZE);
    uint32_t sector_offset = param->offset%FLASH_SECTOR_SIZE;
    size_t erase_size = FLASH_SECTOR_SIZE * ((sector_offset + param->len)/FLASH_SECTOR_SIZE + ((sector_offset + param->len)%FLASH_SECTOR_SIZE == 0 ? 0 : 1));
    flash_range_erase(flash_sector_start, erase_size);
    uint32_t flash_page_start = FLASH_PAGE_SIZE * (param->offset/FLASH_PAGE_SIZE);
    uint32_t page_offset = param->offset%FLASH_PAGE_SIZE;
    size_t program_size = FLASH_PAGE_SIZE * ((page_offset + param->len)/FLASH_PAGE_SIZE + ((page_offset + param->len)%FLASH_PAGE_SIZE == 0 ? 0 : 1));
    uint8_t data[program_size];
    memset(data, 0xFF, sizeof(data));
    memcpy(data+page_offset, param->data, param->len);
    flash_range_program(flash_page_start, data, program_size);
    restore_interrupts(ints);
}

void write_to_flash(const void * data, uint32_t address, size_t size) {
    if(flash_safe_execute_core_init()) {
        struct write_to_flash_params p = {data, address, size};
        flash_safe_execute(_write_to_flash, (void*)&p, UINT32_MAX);
        flash_safe_execute_core_deinit();
    }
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
            0xDEADBEEF
    };
    write_bank_metadata_to_flash(&bm);
    return bm;
}

struct bank_metadata read_bank_metadata() {
    struct bank_metadata * bm = (struct bank_metadata *)(XIP_BASE + get_bank_metadata_physical_address());
    if(bm->dirty == 0xDEADBEEF) return create_empty_bank_metadata();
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
    memcpy(bm.names[bank], EMPTY_BANK_STRING, sizeof(EMPTY_BANK_STRING));
    write_bank_metadata_to_flash(&bm);
}

void delete_all_banks() {
    for(int i = 0; i<TOTAL_BANKS; i++) delete_bank(i);
}

void update_bank(int bank, uint8_t * program, size_t program_len) {
    hard_assert(bank<TOTAL_BANKS);
    struct bank_metadata bm = read_bank_metadata();
    memset(bm.names[bank], ' ', sizeof(bm.names[bank]));
    uint8_t name[] = NO_NAME_BANK_STRING; // TODO: parse name here

    printf("updating bank\n");
    // program starts with JR, reading it's name
    // name i
    if (program[0] == 0x18) {
        int offset = 2;     // offset for program name in bytes 
        int i = 0;
        while (program[i + offset] != 0 && i < 16) {
            name[i] = program[i + offset];
            i++;
        }
        // pad with spaces if name short 
        while (i < 16) name[i++] = (uint8_t)' ';
        printf("finished reading program name\n");
        printf("read: '%s'\n", name);
    }

    memcpy(bm.names[bank], name, 16); //magic
    bm.size[bank] = program_len;
    write_bank_metadata_to_flash(&bm);
    write_to_flash(program,get_bank_physical_address(bank),program_len);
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
    write_display(15, 0, (options_state == 3), false, "Exit")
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