#include "pico/stdlib.h"


// SPI Defines
// We are going to use SPI 0, and allocate it to the following GPIO pins
// Pins can be changed, see the GPIO function select table in the datasheet for information on GPIO assignments
//
#define SPI_PORT spi0
//
#define PIN_MISO 4
#define PIN_MDISP 11
#define PIN_MDATA 10
#define PIN_MCLK 2
#define PIN_MOSI 3
//
#define PIN_MODE0 14
#define PIN_MODE1 15
#define PIN_BUSREQ 9
#define PIN_RESET 12
//
#define PIN_MRES 27
#define PIN_MNEXT 26
//
#define PIN_MCPUCLK 13
//
#define PIN_MEMRD 28 // active low
#define PIN_MEMWR 29 // active low
//
#define PIN_BUSACK 1
#define PIN_MINT 0
#define PIN_KEYRUN 6
//
#define PIN_PROBE 8 // 1 if z80 is in control, 0 if RP is in control
//
#define PIN_ALTFN 7 // whatever is needed for an extra pin to toggle state
//
#define TOTAL_RAM_LEN 0x8000
#define VIDEO_RAM_START 0x7700
#define VIDEO_RAM_LEN 0x0900
#define PROGRAM_RAM_START 0x0000
#define PROGRAM_RAM_LEN VIDEO_RAM_START

#define PIN_MNEXT_MASK (1u << PIN_MNEXT)
#define PIN_MEMRD_MASK (1u << PIN_MEMRD)
#define PIN_MCLK_MASK (1u << PIN_MCLK)
#define PIN_MODE0_MASK (1u << PIN_MODE0)
#define PIN_MODE1_MASK (1u << PIN_MODE1)
#define PIN_KEYRUN_MASK (1u << PIN_KEYRUN)

//
// shift register modes. Check https://assets.nexperia.com/documents/data-sheet/74HC299.pdf
//
#define SHR_MODE_OUT 0x00
#define SHR_MODE_SHIFT 0x01
#define SHR_MODE_UNUSED 0x02
#define SHR_MODE_LOAD 0x03

//
// Key system constants
//
#define Z80_FREQUENCY 6000000     // 6 MHz
#define OLED_REFRESH_PERIOD_MS 50 //
#define INT_PULSE_LEN_US 10       // Duration of -INT pulse
#define DEBOUNCE_COUNT 1000       // Number of input pin readouts without change, before conclusion that contacts settled
#define DISPLAY_DIMMED 0x20       // Contrast level for dimmed display
#define DISPLAY_NORMAL 0x80       // Contrasl level for normal display

//
/* TODO!!!
--    Centralizovati glavne konstante, npr Refresh Rate, Z80 clock, interrupt frequency...
--    Implementirati sistemske konstante
--    Napraviti PIO 6 MHz bez cekanja, sa deliocem frekvencije
    Napraviti interrupt na PIO
    Napraviti vram_advance na PIO
    Prepakovati kod u smislene celine
    Display dim ako RP kontrolise displej i nista se ne desi 1 minut ili sl.
--    Probati kod na jednom jezgru, mozda nema potrebe za komplikovanjem stvari sada kada USB vise nije opcija.Treba da doprinse stabilnosti
--    Proveriti sta moze TinyUSB // odbaceno kao opcija
--    Odbaciti scroll varijantu iz tty, dovoljno je na poziciji x, y stampati string s

    Kako da iskoristimo LED na RP? Crveno za wait for data, zeleno za z80?
*/

struct __attribute__((packed)) bank_metadata {
    char names[16][16];
    uint16_t size[16];
    uint32_t dirty;
};

typedef enum {
    SPLASH = 0,
    HOME,
    DOUBLE,
    MENU_STATES_COUNT
} menu_state_t;

typedef enum {
    BUTTON_NONE = 0,
    BUTTON_SHORT,
    BUTTON_DOUBLE,
    BUTTON_LONG
} button_event_t;

typedef enum {
    NONE = 0,
    PRESSED,
    RELEASED
} button_state_t;