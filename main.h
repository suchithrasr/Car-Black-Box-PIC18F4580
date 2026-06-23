#ifndef MAIN_H
#define MAIN_H

#include "clcd.h"
#include "ds1307.h"
#include "i2c.h"
#include "adc.h"
#include "matrix_keypad.h"
#include "eeprom.h"
#include "uart.h"

#define DASHBOARD   0 // define dashboard state
#define MENU        1 //define menu state
#define VIEW_LOG    2
#define CLEAR_LOG   3
#define DOWNLOAD    4
#define SET_TIME    5

/* ------------------------------------------------------------------ */
/* Gear name table index -> display string                             */
/*   0=GN  1=G1  2=G2  3=G3  4=G4  5=G5  6=GR  7=_C                 */
/* ------------------------------------------------------------------ */
extern const char *gear_str[8];

extern char log_addr;
extern char event_index;

extern unsigned char state;             /* current app state           */
extern unsigned char menu_index;        /* menu scroll index           */
extern unsigned char menu_cursor;       /* menu cursor row (0 or 1)    */

/*-------- Dashboard Function Prototype ----------*/
void update_time(unsigned char*time);
unsigned int get_speed(void);
unsigned char get_gear(unsigned char key);
void display_dashboard(unsigned char *time, unsigned int speed, unsigned char gear);


/* -------- Menu Screen Function Prototype ---------*/
void display_menu(unsigned char key);
void write_log(const char *time, char *speed_buff, char gear_index);
void view_log(char key);
void clear_log(void);
void download_log(void);
void set_time(unsigned char *time,unsigned char key);

#endif

