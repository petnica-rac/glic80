#include <stdio.h>
#include <defs.h>
#include "pico/stdlib.h"

typedef enum {
    S_MAIN_SCREEN, 
    S_BANK_SELECTION_SCREEN, 
    S_OPTIONS_SCREEN_CODE_SAVE, 
    S_OPTIONS_SCREEN_DELETE_BANK, 
    S_OPTIONS_SCREEN_DELETE_ALL_BANKS, 
    S_OPTIONS_SCREEN_EXIT, 
    S_LOADING_SCREEN, 
    S_SPLASH_SCREEN, 
    S_CREDITS_SCREEN, 
    S_Z80
} State;

typedef enum {
    E_SHORT_PRESS, 
    E_LONG_PRESS, 
    E_DOUBLE_PRESS, 
    E_CODE_LOADING, 
    E_CODE_LOADED
} Event;

typedef void (*Action)(void);

typedef struct {
    State from;
    Event on;
    State to;
    Action action; //null
} TransitionTable;

typedef struct {
    State s;
    const TransitionTable *t;
    int table_len;
} FSM;

extern int write_program();       // z80.c
extern void give_display();       // display.c
extern void verification_error(); // menu.c
extern void delete_all_banks();   // bank.c
extern void delete_bank(int bank);// bank.c
extern uint8_t program[];                                                                        // z80.c
extern int program_len;                                                                          // z80.c
extern int bank_id;                                                                              // main.c
extern void update_bank(int bank, uint8_t * program, size_t program_len);                        // bank.c
extern void splash_screen();      // menu.c
extern void take_display();       // display.c
extern void print_loading_screen();     // menu.c
extern void print_credits_screen();     // menu.c
extern void print_options_screen();     // menu.c
extern void options_next();       // menu.c
extern void menu();               // menu.c
extern void show_bank_selection();      // bank_selection.c
extern void save_bank_selection();      // bank_selection.c
extern void bank_selection_next();      // bank_selection.c
extern void do_receive();         // menu.c


void show_splash() {
    splash_screen();
}
void show_main() {
    menu();
}
void show_credits() {
    print_credits_screen();
}
void show_loading() {
    print_loading_screen();
}
//void show_bank_selection();
void use_selected_bank() {
    save_bank_selection();
}
void bank_selection_done() {
    use_selected_bank();
    show_main();
}
//void bank_selection_next();
void show_options() {
    print_options_screen();
}
//void options_next();
void save_code_to_selected_bank() {
    update_bank(bank_id, program, program_len);
}
void option_save_code_to_selected_bank() {
    save_code_to_selected_bank();
    show_main();
}
void delete_selected_bank() {
    delete_bank(0); // TODO: Bokor da implementira lokalno kod sebe na selektovani bank, ne globalni
}
void option_delete_selected_bank() {
    delete_selected_bank();
    show_main();
}
//void delete_all_banks();
void option_delete_all_banks() {
    delete_all_banks();
    show_main();
}
void z80_control_start() {
    if (write_program()) // send program to z80 and reset_cpu()
    {
        verification_error();
    }
    give_display();
}
void z80_control_return() {
    gpio_put(PIN_BUSREQ, 1); // takeover the bus immediately!
    take_display();          // resume control of display, get back to loop to display menu
}

static const TransitionTable TBL[] = {
    {S_SPLASH_SCREEN, E_SHORT_PRESS, S_MAIN_SCREEN, show_main},
    {S_SPLASH_SCREEN, E_LONG_PRESS, S_CREDITS_SCREEN, show_credits},
    {S_CREDITS_SCREEN, E_SHORT_PRESS, S_SPLASH_SCREEN, show_splash},
    {S_MAIN_SCREEN, E_CODE_LOADING, S_LOADING_SCREEN, show_loading},
    {S_LOADING_SCREEN, E_CODE_LOADED, S_MAIN_SCREEN, show_main}, 
    {S_MAIN_SCREEN, E_SHORT_PRESS, S_Z80, z80_control_start},
    {S_Z80, E_SHORT_PRESS, S_MAIN_SCREEN, z80_control_return},
    {S_MAIN_SCREEN, E_DOUBLE_PRESS, S_BANK_SELECTION_SCREEN, show_bank_selection},
    {S_BANK_SELECTION_SCREEN, E_LONG_PRESS, S_MAIN_SCREEN, bank_selection_done}, // save_bank_selection, show_main
    {S_BANK_SELECTION_SCREEN, E_SHORT_PRESS, S_BANK_SELECTION_SCREEN, bank_selection_next},
    {S_MAIN_SCREEN, E_LONG_PRESS, S_OPTIONS_SCREEN_CODE_SAVE, show_options},
    {S_OPTIONS_SCREEN_CODE_SAVE, E_SHORT_PRESS, S_OPTIONS_SCREEN_DELETE_BANK, options_next}, 
    {S_OPTIONS_SCREEN_DELETE_BANK, E_SHORT_PRESS, S_OPTIONS_SCREEN_DELETE_ALL_BANKS, options_next},
    {S_OPTIONS_SCREEN_DELETE_ALL_BANKS, E_SHORT_PRESS, S_OPTIONS_SCREEN_EXIT, options_next},
    {S_OPTIONS_SCREEN_EXIT, E_SHORT_PRESS, S_OPTIONS_SCREEN_CODE_SAVE, options_next},
    {S_OPTIONS_SCREEN_CODE_SAVE, E_LONG_PRESS, S_MAIN_SCREEN, option_save_code_to_selected_bank}, // save_code_to_selected_bank, show_main
    {S_OPTIONS_SCREEN_DELETE_BANK, E_LONG_PRESS, S_MAIN_SCREEN, option_delete_selected_bank}, // delete_selected_bank, show_main
    {S_OPTIONS_SCREEN_DELETE_ALL_BANKS, E_LONG_PRESS, S_MAIN_SCREEN, option_delete_all_banks}, // delete_all_banks, show_main
    {S_OPTIONS_SCREEN_EXIT, E_LONG_PRESS, S_MAIN_SCREEN, show_main}
};

FSM f = { .s = S_SPLASH_SCREEN, .t = TBL, .table_len = (int)(sizeof TBL/sizeof *TBL) };

static void fsm_dispatch(FSM *f, Event e) {
    for (int i = 0; i < f->table_len; ++i) {
        if (f->t[i].from == f->s && f->t[i].on == e) {
            if (f->t[i].action) f->t[i].action();
            f->s = f->t[i].to;
            return;
        }
    }
    // error
}

void on_short_press() {
    fsm_dispatch(&f, E_SHORT_PRESS);
}

void on_long_press() {
    fsm_dispatch(&f, E_LONG_PRESS);
}

void on_double_press() {
    fsm_dispatch(&f, E_DOUBLE_PRESS);
}

void on_receive_start() {
    fsm_dispatch(&f, E_CODE_LOADING);
    do_receive();
}

void on_receive_end() {
    fsm_dispatch(&f, E_CODE_LOADED);
}
void run_simulation() {
    // visited has number of states times 3 possible events -  (1 << (state * 3 + event))
    int visited = 0;
    int total_states = S_Z80 + 1;
    while (1) {
        int state = f.s;
        // event 0 = short press
        // event 1 = long press
        // event 2 = double press
        for (int event = 0; event < 3; ++event) {
            int visit_bit = (1 << (state * 3 + event));
            if ((visited & visit_bit) == 0) {
                visited |= visit_bit;
                switch (event) {
                    case 0:
                        on_short_press();
                        sleep_ms(2000);
                        break;
                    case 1:
                        on_long_press();
                        sleep_ms(2000);
                        break;
                    case 2:
                        on_double_press();
                        sleep_ms(2000);
                        break;
                }
            }
        }
    }
}