#include "ui.h"

#include <stdio.h>
#include <string.h>
#include "pico/stdlib.h"
#include "defs.h"
#include "bank.h"
#include "display.h"
#include "git_version.h"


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
    clear_display();
    write_display(0,  0, false, false, "\x20\x20\x20\x20\x20\x20\x20\x20\x20\x20\x20\x17\x20\x20\x17\x20");
    write_display(1,  0, false, false, "\x20\x20\x20\x20\x20\x20\x20\x20\x20\x20\x20\x20\x17\x17\x20\x20");
    write_display(2,  0, false, false, "\x17\x17\x17\x17\x20\x17\x20\x20\x20\x17\x20\x17\x17\x17\x17\x20");
    write_display(3,  0, false, false, "\x17\x20\x20\x20\x20\x17\x20\x20\x20\x17\x20\x17\x20\x20\x17\x20");
    write_display(4,  0, false, false, "\x17\x20\x17\x17\x20\x17\x20\x20\x20\x17\x20\x17\x20\x20\x20\x20");
    write_display(5,  0, false, false, "\x17\x20\x20\x17\x20\x17\x20\x20\x20\x17\x20\x17\x20\x20\x17\x20");
    write_display(6,  0, false, false, "\x17\x17\x17\x17\x20\x17\x17\x17\x20\x17\x20\x17\x17\x17\x17\x20");
    write_display(7,  0, false, false, "\x20\x20\x20\x20\x20\x20\x20\x20\x20\x20\x20\x20\x20\x20\x20\x20");
    write_display(8,  0, false, false, "\x20\x20\x20\x17\x17\x17\x17\x20\x17\x17\x17\x17\x20\x20\x20\x20");
    write_display(9,  0, false, false, "\x20\x20\x20\x17\x20\x20\x17\x20\x17\x20\x20\x17\x20\x20\x20\x20");
    write_display(10, 0, false, false, "\x20\x20\x20\x17\x17\x17\x17\x20\x17\x20\x20\x17\x20\x20\x20\x20");
    write_display(11, 0, false, false, "\x20\x20\x20\x17\x20\x20\x17\x20\x17\x20\x20\x17\x20\x20\x20\x20");
    write_display(12, 0, false, false, "\x20\x20\x20\x17\x17\x17\x17\x20\x17\x17\x17\x17\x20\x20\x20\x20");
    write_display(13, 0, false, false, "\x20\x20\x20\x20\x20\x20\x20\x20\x20\x20\x20\x20\x20\x20\x20\x20");

    write_display(15, 0, false, false, "PUSH ");
    write_display(15, 5, true, false, "X");
    write_display(15, 7, false, false, "TO START ");
}

void about_screen() {
    clear_display();
    uint8_t row = 0;

    // 50 years of Z80
    write_display(row++, 1, false, false, "50 godina Z80");
    row++;

    // logo animation
    int start_position = 4;
    write_display(row, start_position, true, false, "GLI");
    write_display(row++, start_position+3, false, false, "sa");
    write_display(row, start_position+3, true, false, "C");
    write_display(row++, start_position+3+1, false, false, "aki");
    write_display(row, start_position+3, false, false, "Z");
    write_display(row++, start_position+3+1, true, false, "80");
    row++;

    // build datetime
    static char build_timestamp_str[11] = "YYMMDDHHMM\0";
    static bool build_timestamp_initialized = false;
    if (!build_timestamp_initialized) {
        init_build_timestamp(build_timestamp_str, strlen(build_timestamp_str)+1);
        build_timestamp_initialized = true;
    }
    write_display(row, 0, false, false, "Date:");
    write_display(row++, 5, false, false, build_timestamp_str);
    row++;

    // repository info
    write_display(row++, 0, false, false, "GH:petnica-rac");
    write_display(row++, 0, false, false, "Repo:glic80");
    row++;

    // branch name, commit hash, dirty flag
    char git_short_branch_name[9] = {0};
    snprintf(git_short_branch_name, sizeof(git_short_branch_name), "%.8s", GIT_BRANCH);
    write_display(row, 0, false, false, git_short_branch_name);
    int short_branch_name_len = strlen(git_short_branch_name);
    if(sizeof(GIT_BRANCH)>8+1) {
        char element[2] = {git_short_branch_name[7],0};
        write_display(row, 7, true, false, element);
    }
    write_display(row, short_branch_name_len++, false, false, ":");
    char git_short_hash[7];
    snprintf(git_short_hash, sizeof(git_short_hash), "%.6s", GIT_COMMIT);
    write_display(row, short_branch_name_len, false, false, git_short_hash);
    write_display(row++, 15, GIT_DIRTY, false, GIT_DIRTY ? "d" : " ");
    row++;

    // git describe; row should be at least 14 in case that there is overflow (highly likely)
    int available_rows = 16 - row;
    if(available_rows <= 0) return;
    char git_describe[] = "Firmware:"GIT_DESCRIBE;
    int characters_left = strlen(git_describe)-1;
    for(int i=0; i<available_rows; i++) {
        if(characters_left <= 0) break;
        char part[17];
        snprintf(part, sizeof(part), "%.16s", git_describe + i*16);
        write_display(row+i, 0, false, false, part);
        characters_left -= 16;
        if(available_rows - i - 1 == 0 && characters_left > 0) {
            char element[2] = {part[15],0};
            write_display(row + i, 15, true, false, element);
        }
    }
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
        // draw dot
        write_display(row, 0, false, false, "\x12");
        write_display(row, 2, false, false, "Run program");
    }

    row++;
    // draw two dots
    write_display(row, 0, false, false, "\x10");
    write_display(row, 2, false, false, "Select bank");

    row++;
    // draw line
    write_display(row, 0, false, false, "\x09");
    write_display(row, 2, false, false, "Options");
}

void loading_screen()
{
    clear_display();
    write_display(7, 3, false, false, "LOADING...");
}

static inline void _print_option_on_screen(int option) {
    switch(option) {
        case 0: write_display(option*2, 0, (options_state == option), false, "CLEAR BANK      "); break;
        case 1: write_display(option*2, 0, (options_state == option), false, "CLEAR ALL BANKS "); break;
        case 2: write_display(option*2, 0, (options_state == option), false, "ABOUT           "); break;
        case 3: write_display(15, 0, (options_state == option), false, "EXIT            "); break;
        default: break;
    }
}

void _options_screen(bool just_update_previous_selection)
{
    if(!just_update_previous_selection) {
        clear_display();
        for(int i = 0; i < TOTAL_OPTIONS; i++) _print_option_on_screen(i);
    } else {
        int option = options_state != 0 ? options_state - 1 : TOTAL_OPTIONS - 1;
        _print_option_on_screen(option);
        ++option;
        option %= TOTAL_OPTIONS;
        _print_option_on_screen(option);
    }
}

void options_screen()
{
    options_state = 0;
    _options_screen(false);
}

void options_next()
{
    options_state = (options_state + 1) % TOTAL_OPTIONS;
    _options_screen(true);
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

void _bank_selection_screen(bool just_update_previous_selection) {
    static struct bank_metadata bm;
    if(!just_update_previous_selection) {
        bm = read_bank_metadata();
        clear_display();
        for (uint8_t row = 0; row < TOTAL_BANKS; row++) {
            write_display(row, 0, row == selected_bank, true, (char *)bm.names[row]);
        }
    } else {
        int row = selected_bank != 0 ? selected_bank - 1 : TOTAL_BANKS - 1;
        write_display(row, 0, row == selected_bank, true, (char *)bm.names[row]);
        ++row;
        row %= TOTAL_BANKS;
        write_display(row, 0, row == selected_bank, true, (char *)bm.names[row]);
    }
}

// displays bank selection menu
void bank_selection_screen() {
    selected_bank = get_bank_id();
    _bank_selection_screen(false);
}

void save_bank_selection() {
    set_bank_id(selected_bank);
    set_bank_selected(true);
}

void bank_selection_next() {
    selected_bank = (selected_bank + 1) % TOTAL_BANKS;
    // refresh display
    _bank_selection_screen(true);
}
