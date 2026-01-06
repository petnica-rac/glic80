#include "menu_fsm.h"

#include <stdio.h>
#include <defs.h>
#include "pico/stdlib.h"
#include "input.h"
#include "bank.h"
#include "ui.h"
#include "z80.h"

typedef enum {
    S_MAIN_SCREEN, 
    S_BANK_SELECTION_SCREEN, 
    S_OPTIONS_SCREEN_CLEAR_BANK, 
    S_OPTIONS_SCREEN_CLEAR_ALL_BANKS, 
    S_OPTIONS_SCREEN_ABOUT, 
    S_OPTIONS_SCREEN_EXIT, 
    S_LOADING_SCREEN, 
    S_SPLASH_SCREEN, 
    S_ABOUT_SCREEN, 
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

extern FSM f;

// ui ops
void show_splash() {
    splash_screen();
}
void show_main() {
    enable_double_button();
    main_screen();
}

void show_loading() {
    loading_screen();
}

void code_loading() {
    show_loading();
    do_receive();
}

void show_bank_selection() {
    disable_double_button();
    bank_selection_screen();
}

void use_selected_bank() {
    // save selected bank from menu
    // into `bank_id` variable
    save_bank_selection();

    // if selected bank is empty and program
    // is loaded into RAM, save the program into the bank
    int selected_bank = get_bank_id();
    struct bank_metadata bm = read_bank_metadata();
    printf("Using bank %d of size %d\n", selected_bank, bm.size[selected_bank]);
    if (bm.size[selected_bank] == 0 && get_program_length() > 0) {
        printf("saving code to empty bank \n");
        save_code_to_current_bank();
    }
}

void bank_selection_done() {
    use_selected_bank();
    show_main();
}

//void bank_selection_next();

void show_options() {
    disable_double_button();
    options_screen();
}

//void options_next();

void option_clear_bank() {
    clear_program();
    if (get_bank_selected())
        delete_current_bank();
    show_main();
}

//void delete_all_banks();

void option_clear_all_banks() {
    clear_program();
    delete_all_banks();
    show_main();
}

void z80_control_start() {
    if(get_program_length() == 0) {
        f.s = S_MAIN_SCREEN;
    } else give_control();
}

void z80_control_return() {
    take_control();
    show_main();
}

void show_about() {
    about_screen();
}

// shows option screen on `about` option
void show_options_about() {
    show_options();
    options_next();
    options_next();
}

static const TransitionTable TBL[] = {
    {S_SPLASH_SCREEN, E_SHORT_PRESS, S_MAIN_SCREEN, show_main},
    {S_MAIN_SCREEN, E_CODE_LOADING, S_LOADING_SCREEN, code_loading}, // show_loading, do_receive
    {S_LOADING_SCREEN, E_CODE_LOADED, S_MAIN_SCREEN, show_main}, 
    {S_MAIN_SCREEN, E_SHORT_PRESS, S_Z80, z80_control_start},
    {S_Z80, E_SHORT_PRESS, S_MAIN_SCREEN, z80_control_return}, // take_control, show_main
    {S_MAIN_SCREEN, E_DOUBLE_PRESS, S_BANK_SELECTION_SCREEN, show_bank_selection},
    {S_BANK_SELECTION_SCREEN, E_LONG_PRESS, S_MAIN_SCREEN, bank_selection_done}, // save_bank_selection, show_main
    {S_BANK_SELECTION_SCREEN, E_SHORT_PRESS, S_BANK_SELECTION_SCREEN, bank_selection_next},
    {S_MAIN_SCREEN, E_LONG_PRESS, S_OPTIONS_SCREEN_CLEAR_BANK, show_options},
    {S_OPTIONS_SCREEN_CLEAR_BANK, E_SHORT_PRESS, S_OPTIONS_SCREEN_CLEAR_ALL_BANKS, options_next}, 
    {S_OPTIONS_SCREEN_CLEAR_ALL_BANKS, E_SHORT_PRESS, S_OPTIONS_SCREEN_ABOUT, options_next},
    {S_OPTIONS_SCREEN_ABOUT, E_SHORT_PRESS, S_OPTIONS_SCREEN_EXIT, options_next},
    {S_OPTIONS_SCREEN_EXIT, E_SHORT_PRESS, S_OPTIONS_SCREEN_CLEAR_BANK, options_next},
    {S_OPTIONS_SCREEN_CLEAR_BANK, E_LONG_PRESS, S_MAIN_SCREEN, option_clear_bank}, // clear_program, delete_current_bank, show_main
    {S_OPTIONS_SCREEN_CLEAR_ALL_BANKS, E_LONG_PRESS, S_MAIN_SCREEN, option_clear_all_banks}, // clear_program, delete_all_banks, show_main
    {S_OPTIONS_SCREEN_ABOUT, E_LONG_PRESS, S_ABOUT_SCREEN, show_about},
    {S_ABOUT_SCREEN, E_SHORT_PRESS, S_OPTIONS_SCREEN_ABOUT, show_options_about}, // show_options, options_next, options_next
    {S_OPTIONS_SCREEN_EXIT, E_LONG_PRESS, S_MAIN_SCREEN, show_main}
};

FSM f = { .s = S_SPLASH_SCREEN, .t = TBL, .table_len = (int)(sizeof TBL/sizeof *TBL) };

static void fsm_dispatch(FSM *f, Event e) {
    for (int i = 0; i < f->table_len; ++i) {
        if (f->t[i].from == f->s && f->t[i].on == e) {
            Action fun = f->t[i].action;
            f->s = f->t[i].to;
            if (fun) fun();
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