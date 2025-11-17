#include "display.h"

#include <string.h>
#include <stdio.h>

#include "hardware/spi.h"
#include "hardware/pio.h"
#include "pico/multicore.h"
#include "pico/flash.h"

#include "defs.h"

//
// Here we have routines that will be run on a second core.
// Basically, it boils down to display refresh and control.
// The idea is to set up a timer which will fire regulary and initiate video ram copy, display refresh and z80 INT pin control.
// The loop is supposed to be controled from main core, so that process can be interrupted and
// control over display taken over.
//

extern uint8_t VFont[];

// 2 kB + 256 bytes of video ram is stored here
uint8_t video_ram[VIDEO_RAM_LEN];

static struct repeating_timer oled_refresh_timer;
// flag set by timer IRQ to request a refresh handled on core1
static volatile bool oled_refresh_pending = false;
// track if display is given
static bool display_given = false;
static bool timer_started = false;

// set shift register mode sets S0 and S1 pins on HCT299
// valid modes:
//  SHR_MODE_OUT:       hold, ignore clock
//  SHR_MODE_SHIFT:     shift right on clock, Q0 -> -> Q7
//  SHR_MODE_UNUSED:    shift left on clock, Q7 -> -> Q0
//  SHR_MODE_LOAD:      parallel load on rising clock edge
void shift_register_mode(uint8_t mode)
{
    gpio_put(PIN_MODE0, mode & 0x01);
    gpio_put(PIN_MODE1, mode & 0x02);
}

// next_address generates one clock impuls to the counters
void next_address()
{
    // this needs to be fast... So, lets dig under the hood :)
    sio_hw->gpio_clr = PIN_MNEXT_MASK;
    sio_hw->gpio_set = PIN_MNEXT_MASK;
}

// function sends 1 us high pulse to gpio27
void vram_reset_counters()
{
    gpio_put(PIN_MRES, 1);
    sleep_us(1);
    //printf("vram_reset_counters end\n");
    gpio_put(PIN_MRES, 0);
    next_address(); // the contents of HC590 output register is always one clock behind... So, here it is!
}

// vram_advance counts 30k addresses and prepares counters for video RAM transfer
// it assumes that counters are already reset to 0x0000
void vram_advance()
{
    vram_reset_counters();

    for (int i = 0; i < VIDEO_RAM_START - 1; i++) // 32k - 2k - 1
    {
        // this needs to be fast... So, lets dig under the hood :)
        sio_hw->gpio_clr = PIN_MNEXT_MASK;
        sio_hw->gpio_set = PIN_MNEXT_MASK;
        // next_address();
    }
}

// function floats the Z80 CPU, takes over the bus and copies video ram to video_ram.
// then it releases control of the bus back to CPU and generates an interrupt by making another clock, ie, wrapping over to 0x8000.
// It assumes that counters are already set to 0x77ff. (32k - 2k -1)
void vram_copy()
{
    // At 10 MHz, vram transfer should last around 5.2 ms
    spi_set_baudrate(SPI_PORT, 10000000);
    //
    gpio_put(PIN_BUSREQ, 1);
    while (gpio_get(PIN_BUSACK)) // wait for -BUSACK to acknowledge
        ;                        //
    //
    // by now, Z80 should have been released the bus and the counters have outputs enabled.
    //
    for (int i = 0; i < VIDEO_RAM_LEN; i++)
    {
#if false
        // This needs to be much, much faster!
        next_address();                                      // go forward...
        shift_register_mode(SHR_MODE_LOAD);                  // set shift register to accept the data
        gpio_set_function(PIN_MCLK, GPIO_FUNC_SIO);          // the pin is supposed to be high!
        gpio_put(PIN_MEMRD, 0);                              // activate read
        gpio_put(PIN_MCLK, 0);                               // dive clock line low
        gpio_put(PIN_MCLK, 1);                               // drive clock line high - data from memory is captured!
        gpio_put(PIN_MEMRD, 1);                              // deactivate read
        gpio_set_function(PIN_MCLK, GPIO_FUNC_SPI);          // give the pin back to SPI controller
        shift_register_mode(SHR_MODE_SHIFT);                 // set shift register to shift out accepted data
        spi_read_blocking(SPI_PORT, 0x00, &video_ram[i], 1); // read data from shift register into video ram
#else
        // With a bit of luck...
        sio_hw->gpio_clr = PIN_MEMRD_MASK | PIN_MCLK_MASK | PIN_MNEXT_MASK;  // clear MEMRD, MCLK and MNEXT
        sio_hw->gpio_set = PIN_MODE1_MASK | PIN_MODE0_MASK | PIN_MNEXT_MASK; // set load mode and MNEXT - this generates next address!
        gpio_set_function(PIN_MCLK, GPIO_FUNC_SIO);                          // the pin is supposed to be high!
        sio_hw->gpio_set = PIN_MCLK_MASK;                                    // the data is in the shift register :)
        gpio_set_function(PIN_MCLK, GPIO_FUNC_SPI);                          // give the pin back to SPI controller
        sio_hw->gpio_set = PIN_MEMRD_MASK;                                   // finish memory read cycle
        sio_hw->gpio_clr = PIN_MODE1_MASK;                                   // set shift register to shift right mode
        spi_read_blocking(SPI_PORT, 0x00, &video_ram[i], 1);                 // read data from shift register into video ram
#endif
    }
    shift_register_mode(SHR_MODE_LOAD);  // relax shift register
                                         //
    gpio_put(PIN_BUSREQ, 0);             // release the bus
    while (!gpio_get(PIN_BUSACK))        // wait for -BUSACK to deactivate
        ;                                //
    spi_set_baudrate(SPI_PORT, 4000000); // Restore SPI to 4 MHz
}

// Activates -INT line for 10 us
void make_int()
{
    gpio_put(PIN_MINT, 1);             // <- this will acctivate INT line!
    busy_wait_us_32(INT_PULSE_LEN_US); // To be determined by experiment...
    gpio_put(PIN_MINT, 0);             // <- this will deacctivate INT line!
}

// Send command to OLED
void send_oled_command(uint8_t cmd)
{
    gpio_put(PIN_MDISP, 0);                // display CS active
    gpio_put(PIN_MDATA, 0);                // command register
    spi_write_blocking(SPI_PORT, &cmd, 1); // send data to SPI
    gpio_put(PIN_MDISP, 1);                // display CS inactive
}

// Send data to OLED
void send_oled_data(uint8_t byte)
{
    gpio_put(PIN_MDISP, 0);                 // display CS active
    gpio_put(PIN_MDATA, 1);                 // data register
    spi_write_blocking(SPI_PORT, &byte, 1); // send data to SPI
    gpio_put(PIN_MDISP, 1);                 // display CS inactive
}

void cursor(uint8_t row, uint8_t col)
{
    uint8_t rr = row & 0x0f;
    uint8_t cc = col & 0x7f;
    send_oled_command(0xb0 | rr);                 // Page address
    send_oled_command(0x00 | (cc & 0x0f));        // Lower column address
    send_oled_command(0x10 | ((cc >> 4) & 0x07)); // Higher column address
}

// Clears OLED display
void clear_display()
{
    for (uint8_t page = 0; page < 16; page++)
    {
        // set page address
        send_oled_command(0xb0 | page);
        // set column address
        send_oled_command(0x00);
        send_oled_command(0x10);
        for (uint8_t pos = 0; pos < 128; pos++)
        {
            send_oled_data(0x00);
        }
    }
    cursor(0, 0);
}

// oled_dimmed reduces display contrast if on is true
void oled_dimmed(bool on)
{
    send_oled_command(0x81);
    if (on)
    {
        send_oled_command(DISPLAY_DIMMED);
    }
    else
    {
        send_oled_command(DISPLAY_NORMAL);
    }
}

// initializes display
void display_init()
{
    sleep_ms(120);           // datasheet says 100 ms min.
                             //
    send_oled_command(0xdc); // Display start line to zero
    send_oled_command(0x00);
    //
    send_oled_command(0xd3); // Display offset to zero
    send_oled_command(0x00);
    //
    clear_display();
    oled_dimmed(false);      // Set contrast
    send_oled_command(0xaf); // Display ON
    sleep_ms(100);           // As instructed by datasheet https://www.displayfuture.com/Display/datasheet/controller/SH1107.pdf
}

//
// send_display sends video_ram to display
//
void send_display()
{
    gpio_put(PIN_ALTFN, 1); // This will allow for measurements..
    int index = 0;
    for (uint8_t page = 0; page < 16; page++)
    {
        // set page address
        send_oled_command(0xb0 | page);
        // set column address
        send_oled_command(0x00);
        send_oled_command(0x10);

        for(uint8_t i = 0; i < 16; i++)
        {
            uint8_t ch = video_ram[page * 16 + i];
            if(ch)
            {
                if (ch & 0x80)
                {
                    for (int j = 0; j < 8; j++)
                    {
                        send_oled_data(~VFont[((ch & 0x7f) << 3) + j]);
                    }
                }
                else  // (ch > 127)
                {
                    for (int j = 0; j < 8; j++)
                    {
                        send_oled_data(VFont[(ch << 3) + j]);
                    }
                }
            }
            else
            {
                for (int j = 0; j < 8; j++)
                {
                    send_oled_data(video_ram[(((page << 4) + i) << 3) + 256 + j]);
                }
            }
        }
// #if true  // 7 ms
        // for (uint8_t pos = 0; pos < 128; pos++)
        // {
        //     send_oled_data(video_ram[index++]);
        // }
// #else
//         // Send data to OLED a bit faster.  (4.5 ms, but with side effects. To be explored...)
//         gpio_put(PIN_MDISP, 0);                               // display CS active
//         gpio_put(PIN_MDATA, 1);                               // data register
//         spi_write_blocking(SPI_PORT, &video_ram[index], 128); // send data to SPI
//         gpio_put(PIN_MDISP, 1);                               // display CS inactive
//         index += 128;
// #endif
    }
    gpio_put(PIN_ALTFN, 0);
}

// write string send a string pointed to by c to OLED display at current cursor position.
// writes past the right OLED edge are wrapped to next line.
void write_string(char *c, bool reverse)
{
    for (char *cc = c; *cc != 0; cc++)
    {
        int font = *cc << 3;

        if (reverse)
            for (int i = 0; i < 8; i++)
            {
                send_oled_data(~VFont[font + i]);
            }
        else
            for (int i = 0; i < 8; i++)
            {
                send_oled_data(VFont[font + i]);
            }
    }
}

// write_display writes message at position given by row and column.
// if inverse, the message will be written inversed
// if clear, the space in the row after the message will be cleared.
void write_display(uint8_t row, uint8_t column, bool inverse, bool clear, char *message)
{
    column *= 8;
    cursor(row, column);
    write_string(message, inverse);
    if (clear)
    {
        for (int col = column + strlen(message); col < 16; col++)
        {
            for (int i = 0; i < 8; i++)
            {
                send_oled_data(0x00);
            }
        }
    }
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

void __no_inline_not_in_flash_func(display_z80_vram)() {
    vram_advance();
    vram_copy();  // blocking ~5ms
    send_display(); // blocking ~7ms
    make_int();
}

void __no_inline_not_in_flash_func(do_work)() {
    while (1) {
        if (oled_refresh_pending)
        {
            //printf("%d", oled_refresh_pending);
            oled_refresh_pending = false;
            display_z80_vram();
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