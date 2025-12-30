#include "ui.h"

#include <stdio.h>
#include <string.h>
#include "pico/stdlib.h"
#include "defs.h"
#include "bank.h"
#include "display.h"


uint8_t options_state = 0;
int selected_bank = 0;      // currently selected bank in the menu


// flag indicating whether a flash bank is selected 
bool bank_selected = false;
bool get_bank_selected() {return bank_selected;}
void set_bank_selected(bool selected) {bank_selected=selected;}


static int month_str_to_num(const char *m) {
    if (strcmp(m,"Jan")==0) return 1;
    else if (strcmp(m,"Feb")==0) return 2;
    else if (strcmp(m,"Mar")==0) return 3;
    else if (strcmp(m,"Apr")==0) return 4;
    else if (strcmp(m,"May")==0) return 5;
    else if (strcmp(m,"Jun")==0) return 6;
    else if (strcmp(m,"Jul")==0) return 7;
    else if (strcmp(m,"Aug")==0) return 8;
    else if (strcmp(m,"Sep")==0) return 9;
    else if (strcmp(m,"Oct")==0) return 10;
    else if (strcmp(m,"Nov")==0) return 11;
    else if (strcmp(m,"Dec")==0) return 12;
    else return 0;
}

static void init_build_timestamp(char* build_timestamp_str, size_t size) {
    const char *date = __DATE__; /* "Mmm dd yyyy" */
    const char *time = __TIME__; /* "hh:mm:ss" */
    char mon[4];
    int day, year, hour, min, sec;
    if (sscanf(date, "%3s %d %d", mon, &day, &year) != 3) return;
    if (sscanf(time, "%d:%d:%d", &hour, &min, &sec) != 3) return;
    int month = month_str_to_num(mon);
    int yy = year % 100;
    snprintf(build_timestamp_str, size, "%02d%02d%02d%02d%02d", yy, month, day, hour, min);
}

//--------------------------------------------------------
// DEBUG

void short_screen()
{
    write_display(0, 0, false, false, "SHORT PRESSED");
}

void double_screen()
{
    write_display(0, 0, false, false, "DOUBLE PRESSED");
}

void long_press_screen()
{
    write_display(0, 0, false, false, "LONG PRESSED");
}

//---------------------------------------------------------

void splash_screen()
{
    static char build_timestamp_str[11] = "YYMMDDHHMM\0";
    static bool build_timestamp_initialized = false;
    if (!build_timestamp_initialized) {
        init_build_timestamp(build_timestamp_str, strlen(build_timestamp_str)+1);
        build_timestamp_initialized = true;
    }
    clear_display();
    write_display(0,  0, false, false, build_timestamp_str);
    write_display(0,  strlen(build_timestamp_str), false, false, " \x17\x20\x20\x17\x20");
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

void credits_screen()
{
    clear_display();
    int row = 0;
    int start_position = 4;
    write_display(row, start_position, false, false, "GLIC/80");
    row = 4;
    write_display(row, start_position, true, false, "GLI");
    write_display(row++, start_position+3, false, false, "sin");
    write_display(row, start_position+3, true, false, "C");
    write_display(row++, start_position+3+1, false, false, "aki");
    write_display(row++, start_position+3+1, true, false, "/");
    write_display(row, start_position+3+1, false, false, "Z");
    write_display(row++, start_position+3+1+1, true, false, "80");
    row = 11;
    write_display(row, 0, false, false, "fmaster");
    write_display(row++, 9, false, false, "nkusla");
    write_display(row++, 5, false, false, "eru27");
    write_display(row, 0, false, false, "blin04");
    write_display(row, 7, false, false, "snstefan");
    row = 15;
    write_display(row, 1, true, false, "50 godina Z80!");
}

void main_screen()
{
    uint8_t program_name[BANK_NAME_MAX_LEN + 1] = EMPTY_BANK_STRING;
    int program_length = 0;

    // read necessary info about program in RAM or in bank
    if (get_bank_selected()) {
        load_bank(get_bank_id());
        struct bank_metadata bm = read_bank_metadata();
        program_length = bm.size[get_bank_id()];
        memcpy(program_name, bm.names[get_bank_id()], BANK_NAME_MAX_LEN + 1);
    }
    else {
        read_program_name(program_name);
        program_length = get_program_length();
        if (program_length > 0)
            read_program_name(program_name);
    }

    uint8_t row = 0;
    printf("Entering menu...%d\n", program_length);
    clear_display();
    char buf[17];
    if (get_bank_selected())
        sprintf(buf, "BANK %d", get_bank_id());
    else 
        sprintf(buf, "TEMP");    

    write_display(row++, 0, false, false, buf);
    row++;

    write_display(row++, 0, false, false, (char *)program_name);
    sprintf(buf, "%d bytes", program_length);

    write_display(row++, 0, false, false, buf);
    row = 13;
    if(program_length > 0) {
        write_display(row, 0, false, false, ". ");
        write_display(row, 4, false, false, "to run");
    }
    row++;
    write_display(row, 0, false, false, "..");
    write_display(row, 4, false, false, "select bank");
    row++;
    write_display(row, 0, false, false, "__");
    write_display(row, 4, false, false, "options");
}

void loading_screen()
{
    clear_display();
    write_display(7, 0, false, false, "LOADING CODE...");
}

void _options_screen()
{
    clear_display();
    write_display(0, 0, (options_state == 0), false, "CLEAR BANK");
    write_display(2, 0, (options_state == 1), false, "CLEAR ALL BANKS");
    write_display(4, 0, (options_state == 2), false, "ABOUT");
    write_display(15, 0, (options_state == 3), false, "EXIT");
}

void options_screen()
{
    options_state = 0;
    _options_screen();
}

void options_next()
{
    options_state = (options_state + 1) % 4;
    _options_screen();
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

void _bank_selection_screen() {
    struct bank_metadata bm = read_bank_metadata();
    clear_display();
    for (uint8_t row = 0; row < TOTAL_BANKS; row++) {
        write_display(row, 0, row == selected_bank, true, (char *)bm.names[row]);
    }
}

// displays bank selection menu
void bank_selection_screen() {
    selected_bank = get_bank_id();
    _bank_selection_screen();
}

void save_bank_selection() {
    set_bank_id(selected_bank);
    set_bank_selected(true);
}

void bank_selection_next() {
    selected_bank = (selected_bank + 1) % TOTAL_BANKS;
    // refresh display
    _bank_selection_screen();
}
