#include "multicore.h"

#include "bank.h"
#include "display.h"
#include "defs.h"

#include "hardware/flash.h"
#include "pico/flash.h"
#include "pico/multicore.h"

struct repeating_timer oled_refresh_timer;
// flag set by timer IRQ to request a refresh handled on core1
volatile bool oled_refresh_pending = false;
// track if display is given
bool display_given = false;
bool timer_started = false;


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

struct write_to_flash_params p_data;

void set_flash_operation_request_data(const void * data, uint32_t address, size_t size) {
    p_data.data = data;
    p_data.offset = address;
    p_data.len = size;
}

bool flash_operation_pending = false;
bool flash_operation_finished = true;

void set_flash_operation_pending() {
    flash_operation_finished = false;
    flash_operation_pending = true;
}

bool is_flash_operation_finished() {
    return flash_operation_finished;
}

void __no_inline_not_in_flash_func(do_work)() {
    while (1) {
        if (oled_refresh_pending)
        {
            //printf("%d", oled_refresh_pending);
            oled_refresh_pending = false;
            display_z80_vram();
        }
        if(flash_operation_pending) {
            flash_operation_pending = false;
            _start_safe_write_to_flash(p_data.data, p_data.offset, p_data.len);
            sleep_ms(1000); // wait a bit to ensure flash operation is fully done
            flash_operation_finished = true;
        }
        // small yield to avoid spinning too hard
        sleep_ms(1);
        //printf("0");
    }
}

// Core1 worker: performs the heavy display refresh from z80 vram when requested by timer IRQ
void core1_worker(void) {
    //multicore_lockout_victim_init();
    flash_safe_execute_core_init();
    printf("core1 display worker started in flash safe mode\n");
    do_work();
}

void multicore_z80_display_worker_init() {
    // Launch core1 worker once to handle the expensive display refresh work.
    multicore_launch_core1(core1_worker);
    sleep_ms(100);
}

// refresh_timer_callback is invoked on every refresh timer tick
bool __no_inline_not_in_flash_func(refresh_timer_callback)(__unused struct repeating_timer *t)
{
    // Do not perform long/blocking operations inside the timer callback (it runs in IRQ context).
    // Just request a refresh and return immediately.
    //printf(".");
    oled_refresh_pending = true;
    return true; // keep timer running
}

void timer_pause_z80_display_irq() {
    if(display_given && timer_started) {
        cancel_repeating_timer(&oled_refresh_timer);
        sleep_ms(OLED_REFRESH_PERIOD_MS + 10); // make sure that timer is cancelled and fired!
        timer_started = false;
    }
}

void timer_resume_z80_display_irq() {
    if(display_given && !timer_started) {
        add_repeating_timer_ms(-OLED_REFRESH_PERIOD_MS, refresh_timer_callback, NULL, &oled_refresh_timer); // 20 fps. It takes 1.6 + 5.2 + 6.5 ms to transfer video ram to display.
        timer_started = true;
    }
}

// give_display turns z80 display refresh on
void give_display()
{
    printf("give display\n");
    //printf("\n%d\n", oled_refresh_pending);
    clear_display();
    display_given = true;
    timer_resume_z80_display_irq();
    gpio_put(PIN_PROBE, 1);
    sleep_ms(60);
    printf("display given\n");
}

// take_display stops refreshing display with z80 data
void take_display()
{
    printf("take display\n");
    timer_pause_z80_display_irq();
    display_given = false;
    gpio_put(PIN_PROBE, 0);
    clear_display();
    printf("display taken\n");
}
