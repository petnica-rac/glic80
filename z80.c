//
// This file contains functions to load RAM with z80 machine code
//
#include "pico/stdlib.h"
#include "hardware/spi.h"
#include "hardware/pio.h"

#include "defs.h"

extern void vram_reset_counters();
extern void shift_register_mode(uint8_t mode);
extern void next_address();
extern void send_oled_data(uint8_t byte);

extern void give_display();
extern void take_display();
extern void verification_error();

// 32 kB of ram is stored here...
uint8_t program[TOTAL_RAM_LEN];
int program_len;
uint8_t test[13];

void clear_program()
{
    for (int i = 0; i < TOTAL_RAM_LEN; i++)
    {
        program[i] = 0x00;
    }
    program_len = 0;
}

// reset cpu resets z80 for 100 ms
void reset_cpu()
{
    gpio_put(PIN_BUSREQ, 0); // Release the bus!!!
    gpio_put(PIN_RESET, 1);  // Activate -RESET
    sleep_ms(10);            // wait a bit
    gpio_put(PIN_RESET, 0);  // Deactivate -RESET
}

// writes a byte to a setup address
void write_byte(uint8_t *byte)
{
    shift_register_mode(SHR_MODE_SHIFT);   // set shift register to shift right
    spi_write_blocking(SPI_PORT, byte, 1); // send a byte
    shift_register_mode(SHR_MODE_OUT);     // put data on a databus
    gpio_put(PIN_MEMWR, 0);                // activate write cycle
    sleep_us(1);
    gpio_put(PIN_MEMWR, 1); // finish write cycle
}

// reads a byte from a setup address into provided ptr
void read_byte(uint8_t *into)
{
    shift_register_mode(SHR_MODE_LOAD);         // set shift register to accept the data
    gpio_put(PIN_MEMRD, 0);                     // activate read
    gpio_set_function(PIN_MCLK, GPIO_FUNC_SIO); // the pin is supposed to be high! Borrow it for a jiffy :)
    gpio_put(PIN_MCLK, 0);                      // dive clock line low
    gpio_put(PIN_MCLK, 0);                      // dummy gpio put
    gpio_put(PIN_MCLK, 1);                      // drive clock line high - data from memory is captured!
    gpio_set_function(PIN_MCLK, GPIO_FUNC_SPI); // give the pin back to SPI controller
    gpio_put(PIN_MEMRD, 1);                     // deactivate read
    shift_register_mode(SHR_MODE_SHIFT);        // set shift register to shift out accepted data
    spi_read_blocking(SPI_PORT, 0x00, into, 1); // read data from shift register into video ram
}

// write program transfers data from program[] to z80 RAM.
// After transfer, the z80 is reset.
int write_program()
{
    vram_reset_counters();

    gpio_put(PIN_BUSREQ, 1);
    while (gpio_get(PIN_BUSACK)) // wait for -BUSACK to acknowledge
        ;                        //
    sleep_us(10);                // dummy sleep...
    for (int pc = PROGRAM_RAM_START; pc < TOTAL_RAM_LEN; pc++)
    {
        write_byte(&program[pc]);
        next_address();
    }
    shift_register_mode(SHR_MODE_LOAD); // relax shift register
    sleep_us(10); // dummy sleep...
    //
    // Verify data!
    //
    vram_reset_counters();
    for (int pc = PROGRAM_RAM_START; pc < TOTAL_RAM_LEN; pc++)
    {
        uint8_t byte;
        read_byte(&byte);
        if (byte != program[pc]) {
            return 1;
        }
        next_address();
    }
    shift_register_mode(SHR_MODE_LOAD); // relax shift register
    reset_cpu();
    return 0;
}

void give_control() {
    if (write_program()) // send program to z80 and reset_cpu()
    {
        verification_error();
    }
    give_display();
}

void take_control() {
    gpio_put(PIN_BUSREQ, 1); // takeover the bus immediately!
    take_display();          // resume control of display, get back to loop to display menu
}