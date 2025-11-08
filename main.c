#include <stdio.h>
#include <string.h>
#include "pico/stdlib.h"
#include "hardware/spi.h"
#include "hardware/pio.h"
#include "hardware/clocks.h"

#include "defs.h"

#include "ckdiv.pio.h"

extern void clear_program();      // z80.c
extern int write_program();       // z80.c
extern void verification_error(); // menu.c
extern void reset_cpu();          // z80.c
extern void display_init();       // display.c
extern void menu();               // menu.c
extern bool run_button();         // menu.c
extern void give_display();       // display.c
extern void take_display();       // display.c
extern uint8_t program[];         // z80.c
extern int program_len;           // z80.c
extern const uint8_t * get_bank_read_mm();          // menu.c
extern uint32_t get_bank_physical_address(int i);        // menu.c
extern struct bank_metadata read_bank_metadata();   // menu.c


int bank_id = 15;

// if true, rp is in control of display.
// if false, z80 is in control of display.
bool rp_master;

// set_pin configures pin to SIO, output;
void set_pin(int pin, bool val)
{
    gpio_set_dir(pin, GPIO_OUT);
    gpio_put(pin, val);
}

// this is a raw helper function for use by the user which sets up the GPIO output, and configures the SM to output on a particular pin
void ckdiv_program_init(PIO pio, uint sm, uint offset, uint pin)
{
    pio_gpio_init(pio, pin);
    pio_sm_set_consecutive_pindirs(pio, sm, pin, 1, true);
    pio_sm_config c = ckdiv_program_get_default_config(offset);
    sm_config_set_set_pins(&c, pin, 1);
    float div = clock_get_hz(clk_sys) / Z80_FREQUENCY / 2; // One PIO clock period for each half cycle of z80 clock
    sm_config_set_clkdiv(&c, div);
    pio_sm_init(pio, sm, offset, &c);
}

// init_pins initielizes all used pins.
void init_pins()
{
    gpio_set_function(PIN_MDISP, GPIO_FUNC_SIO);
    gpio_set_function(PIN_MDATA, GPIO_FUNC_SIO);
    gpio_set_function(PIN_MODE0, GPIO_FUNC_SIO);
    gpio_set_function(PIN_MODE1, GPIO_FUNC_SIO);
    gpio_set_function(PIN_BUSREQ, GPIO_FUNC_SIO);
    gpio_set_function(PIN_RESET, GPIO_FUNC_SIO);
    gpio_set_function(PIN_MNEXT, GPIO_FUNC_SIO);
    gpio_set_function(PIN_MRES, GPIO_FUNC_SIO);
    gpio_set_function(PIN_MEMRD, GPIO_FUNC_SIO);
    gpio_set_function(PIN_MEMWR, GPIO_FUNC_SIO);
    gpio_set_function(PIN_MINT, GPIO_FUNC_SIO);
    gpio_set_function(PIN_BUSACK, GPIO_FUNC_SIO);
    gpio_set_function(PIN_PROBE, GPIO_FUNC_SIO);
    gpio_set_function(PIN_ALTFN, GPIO_FUNC_SIO);
    //
    // Chip select is active-low, so we'll initialize it to a driven-high state
    set_pin(PIN_MDISP, 1);
    // MDATA is low
    set_pin(PIN_MDATA, 0);
    // MODE0
    set_pin(PIN_MODE0, 1); // 0x00- hold, ignore clock; 0x01- shift right on clock; 0x02- shift left on clock ;0x03- paralel load on clock
    // MODE1
    set_pin(PIN_MODE1, 1);
    // BUSREQ should be inactive on startup...
    set_pin(PIN_BUSREQ, 0);
    // RESET should be active on startup...
    set_pin(PIN_RESET, 1);
    // MNEXT is inverted, so to rise, it should fall :)
    set_pin(PIN_MNEXT, 1);
    // MRES keeps counters still!
    set_pin(PIN_MRES, 1);
    // MEMRD to inactive
    set_pin(PIN_MEMRD, 1);
    // MEMWR to inactive
    set_pin(PIN_MEMWR, 1);
    // -INT to inactive
    set_pin(PIN_MINT, 0);
    // PROBE says rp is master
    set_pin(PIN_PROBE, 0);
    // ALTFN to inactive
    set_pin(PIN_ALTFN, 0);
    //
    // Input pins...
    //
    // BUSACK is input pin
    gpio_set_dir(PIN_BUSACK, GPIO_IN);
    // KEYOPT is input pin, needs a pullup!
    gpio_set_dir(PIN_KEYRUN, GPIO_IN);
    gpio_pull_up(PIN_KEYRUN);
    //
    // those will be overriden...
    //
    gpio_set_function(PIN_MCLK, GPIO_FUNC_SIO);
    // keep clock line high
    set_pin(PIN_MCLK, 1);
    //
    // SPI initialization @4MHz.
    spi_init(SPI_PORT, 4000 * 1000);
    gpio_set_function(PIN_MISO, GPIO_FUNC_SPI);
    gpio_set_function(PIN_MCLK, GPIO_FUNC_SPI);
    gpio_set_function(PIN_MOSI, GPIO_FUNC_SPI);
    //
    spi_set_slave(SPI_PORT, false);
    spi_set_format(SPI_PORT, 8, SPI_CPOL_1, SPI_CPHA_1, SPI_MSB_FIRST);
    //
    // MCPUCLK is handled by PIO
    //
    // PIO clock generator with divider
    //
    PIO pio = pio0;
    uint offset = pio_add_program(pio, &ckdiv_program);

    ckdiv_program_init(pio, 0, offset, PIN_MCPUCLK);
    pio_sm_set_enabled(pio, 0, true);
}

int main()
{
    uint32_t counter = 0;
    rp_master = true;

    //

    stdio_init_all();

    init_pins();

    reset_cpu();             // dont wait to reset z80
    gpio_put(PIN_BUSREQ, 1); // takeover the bus immediately!

    sleep_ms(1000); // Wait for usb to reconnect...

    display_init();
    clear_program();

    //for(int j = 0; j < 10000; j++) printf("nesto\n");
    const uint8_t * bank_memory = get_bank_read_mm(get_bank_physical_address(bank_id));
    struct bank_metadata m= read_bank_metadata();
    //printf("|%c %c %c|", m.names[0][0],m.names[0][1],m.names[0][2]); 
    //printf("%c %c %c", m.names[1][0],m.names[1][1],m.names[1][2]); 
    //printf("|%d|", m.size[0]); 
    //printf("%c %c %c", m.names[15][0],m.names[15][1],m.names[15][2]); 
    //printf("|%2x|", m.size[15]); 
    program_len = m.size[bank_id];
    //printf("%d %x %x %x", program_len, bank_memory[0], bank_memory[1], bank_memory[2]);
    memcpy(program, bank_memory, program_len);
    /*uint8_t *read_ptr = (uint8_t*)(XIP_BASE+0x1F8000);
    uint32_t i = 0;
    while(read_ptr<XIP_BASE+0x1FFFFF) {
        program[i++] = *(read_ptr++);
    }
    program_len = 0x1FFFFF;*/
/*
    uint8_t *read_ptr = (uint8_t*)(0x001FFFFF+XIP_BASE);
    while(read_ptr>XIP_BASE) {
        printf("%c", *read_ptr);
        read_ptr--;
    }
*/

    while (1)
    {
        if (rp_master)
        {
            menu();              // if menu returns, it means that we have a program!
//            sleep_ms(1000);      // wait a bit so the display can be read
            rp_master = false;   // make note of control release
            if (write_program()) // send program to z80 and reset_cpu()
            {
                verification_error();
            }
            printf("Program verified OK!\n");
            give_display(); // z80 is now in control
            printf("Switching to z80\n");
            continue;
        }
        if (run_button())
        {
            gpio_put(PIN_BUSREQ, 1); // takeover the bus immediately!
            rp_master = true;        // make a note of control takeover
            take_display();          // resume control of display
                                     // get back to loop to display menu
            printf("Switching to rp\n");
        }
    }
}
