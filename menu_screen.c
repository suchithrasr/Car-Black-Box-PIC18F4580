/*
 * File:   menu_screen.c
 * Author: Suchithra S
 *
 * Car Black Box all menu-driven screen functions:
 *
 *   display_menu()   Menu navigation (SW1/SW2 scroll, SW11 select, SW12 back)
 *   view_log()       Scroll through up to 10 EEPROM records (SW1/SW2)
 *   clear_log()      Reset event_index ? 0, show message, auto-return to menu
 *   download_log()   Send all records via UART, show message, auto-return to menu
 *   set_time()       Edit HR/MIN/SEC with blinking, SW2=next field, SW1=inc, SW12=save
 */


#include <xc.h>
#include "main.h"

char log_addr = 0; // next free eeprom byte address
char event_index = 0; // number of records written

/* ================================================================== */
/*  DISPLAY MENU                                                       */
/* ================================================================== */
void display_menu(unsigned char key)
{
    const char *menu[4] = {"View log   ", "Clear log  ", "Download   ", "Set time   "};
    
    if(key == MK_SW1) //SW1 -> move cursor/menu downward  
    {
        /* Move cursor from line1 to line2 */
        if(menu_cursor == 0)
            menu_cursor = 1;
        else 
        {
            /* Scroll menu after reaching second line */
            if(menu_index < 2)
               menu_index++;
        }
    }
    else if(key == MK_SW2) //SW2 -> move cursor/menu upward 
    {
        if(menu_cursor == 1)
            menu_cursor = 0;
        else 
        {
            if(menu_index > 0)
            menu_index--;
        }
    }
    else if(key == MK_SW11) //SW11 -> select highlighted menu item 
    {
        /* Calculate selected menu item number */
        unsigned char select;
        select = menu_index + menu_cursor;
        CLEAR_DISP_SCREEN;
        
        switch(select)
        {
            case 0: 
                state = VIEW_LOG;
                break;
            case 1:
                state = CLEAR_LOG;
                break;
            case 2:
                state = DOWNLOAD;
                break;
            case 3:
                state = SET_TIME;
                break;
            default:
                state = MENU;
                break;
        }
        
        return ;
      
    }
    
    /*------- cursor indicator -------- */
    if(menu_cursor==0)
    {
        clcd_print("*", LINE1(0));
        clcd_print(" ", LINE2(0));
    }
    else 
    {
        clcd_print(" ", LINE1(0));
        clcd_print("*", LINE2(0));
    }
        
    
    /* -------- display menu items ------ */
    clcd_print((const unsigned char*)menu[menu_index], LINE1(2));
    clcd_print((const unsigned char*)menu[menu_index+1], LINE2(2));
    
}

/* ================================================================== */
/*  WRITE LOG  (called from main on gear change)                      */
/*  Record layout: [8 time][3 speed][2 gear] = 13 bytes               */
/* ================================================================== */
void write_log(const char *time, char *speed_buff, char gear_index) {

    int i;
     /* Prevent overflow: max MAX_RECORDS records in EEPROM */
    if(event_index >= MAX_RECORDS)
        return;
    
    /* Store time (8 bytes : "HH:MM:SS") */
    for (i = 0; i < TIME_SIZE; i++) {
        write_eeprom(log_addr++, time[i]);
    }

    /* Store speed (3 bytes: "sss") */
    for ( i = 0; i< SPEED_SIZE; i++) {
        write_eeprom(log_addr++, speed_buff[i]);
    }

    /* Store gear as 2-char string */
    write_eeprom(log_addr++, gear_str[gear_index][0]);
    write_eeprom(log_addr++, gear_str[gear_index][1]);

    event_index++;// Increment event count
}

/* ================================================================== */
/*  VIEW LOG                                                           */
/*  Layout line1: "TIME     SPD GR "                                  */
/*  Layout line2: "HH:MM:SS sss GN "                                  */
/*                 0        9   13                                     */
/* ================================================================== */
void view_log(char key) {

    static unsigned char current_record = 0;

    // No data case
    if (event_index == 0) {
        clcd_print("NO DATA PRESENT", LINE1(0));
        clcd_print("                ", LINE2(0));
        return;
    } 
    
    // Calculate total records
    unsigned char total_records = (unsigned char)event_index;

    // Reset if exceeded
    if (current_record >= total_records)
        current_record = 0;

    // Next record
    if (key == MK_SW1) 
    {
        if (current_record < total_records - 1)
            current_record++;
    } 
        
    // Previous record
    else if (key == MK_SW2) 
    {
        if (current_record > 0)
            current_record--;
    }

    /* Read record from EEPROM */
    unsigned char addr = LOG_START_ADDR + (current_record * RECORD_SIZE);
    unsigned char time_buf[TIME_SIZE  + 1];
    unsigned char spd_buf [SPEED_SIZE + 1];
    unsigned char gear_buf[GEAR_SIZE  + 1];
    int i;

    for(i = 0; i < TIME_SIZE;  i++) 
        time_buf[i]  = read_eeprom(addr++);
    time_buf[i] = '\0';

    for(i = 0; i < SPEED_SIZE; i++) 
        spd_buf[i]   = read_eeprom(addr++);
    spd_buf[i] = '\0';

    gear_buf[0] = read_eeprom(addr++);   /* first  gear char (e.g. 'G') */
    gear_buf[1] = read_eeprom(addr++);   /* second gear char (e.g. '1') */
    gear_buf[2] = '\0';

    clcd_print("TIME     SPD GR ", LINE1(0));
    clcd_print(time_buf,  LINE2(0));
    clcd_print(spd_buf,   LINE2(9));
    clcd_putch(gear_buf[0], LINE2(13));
    clcd_putch(gear_buf[1], LINE2(14));
    
    
    // Exit -> switch back to menu
    if (key == MK_SW11) {
        current_record = 0;
        state = MENU;
        menu_index =0;
        menu_cursor=0;
        CLEAR_DISP_SCREEN;
    }
}

/* ================================================================== */
/*  CLEAR LOG                                                         */
/* ================================================================== */
void clear_log() 
{
    // If no data
    if (event_index == 0) {
        clcd_print("NO DATA TO CLEAR", LINE1(0));
        clcd_print("                ", LINE2(0));
    }
    else
    {
        clcd_print("Clearing...     ", LINE1(0));
        clcd_print("Please wait...  ", LINE2(0));

        /* Physically wipe every byte of every record */
//        unsigned char total_bytes = (unsigned char)(event_index * RECORD_SIZE);
//        unsigned char a;
//        for(a = 0; a < total_bytes; a++)
//            write_eeprom(LOG_START_ADDR + a, 0xFF);

        /* Reset pointers */
        log_addr    = 0;
        event_index = 0;

        /* Delay then confirm */
        for(volatile unsigned int d = 60000; d--;);

        clcd_print("Log Cleared!    ", LINE1(0));
        clcd_print("                ", LINE2(0));
    }

    /*  pause then return to menu */
    for(volatile unsigned int d = 60000; d--;);

    state = MENU;
    menu_index  = 0;
    menu_cursor = 0;
    CLEAR_DISP_SCREEN;
    
}

/* ================================================================== */
/*  DOWNLOAD LOG  (UART)                                              */
/* ================================================================== */
void download_log(void)
{
    if(event_index == 0)
    {
        puts("NO DATA PRESENT\r\n");
    }
    else
    {
        unsigned char total_records = (unsigned char)event_index;
        unsigned char rec;

        puts("TIME     SPD GR\r\n");
        puts("---------------\r\n");

        for(rec = 0; rec < total_records; rec++)
        {
            unsigned char addr = LOG_START_ADDR + (rec * RECORD_SIZE);
            unsigned char buf[20];
            int i = 0, j;

            /* time */
            for(j = 0; j < TIME_SIZE; j++)
                buf[i++] = read_eeprom(addr++);

            buf[i++] = ' ';

            /* speed */
            for(j = 0; j < SPEED_SIZE; j++)
                buf[i++] = read_eeprom(addr++);

            buf[i++] = ' ';

            /* gear (2 chars) */
            buf[i++] = read_eeprom(addr++);
            buf[i++] = read_eeprom(addr++);

            buf[i++] = '\r';
            buf[i++] = '\n';
            buf[i]   = '\0';

            puts(buf);
        }
    }

    /* Return to menu */
    state = MENU;
    menu_index  = 0;
    menu_cursor = 0;
    CLEAR_DISP_SCREEN;
}


/* ================================================================== */
/*  SET TIME                                                          */
/* ================================================================== */
void set_time(unsigned char *time, unsigned char key)
{
   
    static unsigned char field = 0; // currently by default hours

    //blink variable used for blinking
    static unsigned char blink = 0;

    static unsigned char hr;
    static unsigned char min;
    static unsigned char sec;

    static unsigned char once = 1;

    /* Read RTC time only once when entering set_time */

    if(once)
    {
        hr =((time[0] - '0') * 10) + (time[1] - '0');
        min =((time[3] - '0') * 10) + (time[4] - '0');
        sec =((time[6] - '0') * 10) + (time[7] - '0');
        once = 0;
    }
    /* SW2 -> change selected field */
 
    if(key == MK_SW2)
    {
        /* Move field selection cyclically  HR -> MIN -> SEC -> HR */
        field++;
        if(field > 2)
        {
            field = 0;
        }
        blink = 0; // restart blink cycle
    }
    /* SW1 -> increment selected field */
    if(key == MK_SW1)
    {
        if(field == 0)
        {
            hr++;
            if(hr >= 24)
            {
                hr = 0;
            }
        }
        else if(field == 1)
        {
            min++;
            if(min >= 60)
            {
                min = 0;
            }
        }
        else if(field == 2)
        {
            sec++;
            if(sec >= 60)
            {
                sec = 0;
            }
        }
    }
    /* SW12 -> save edited time into RTC */
    if(key == MK_SW12)
    {
        unsigned char hr_bcd;
        unsigned char min_bcd;
        unsigned char sec_bcd;

        /* DS1307 RTC stores data in BCD format.
         * Decimal must be converted to BCD.
         * Example:
         * 25 decimal -> 0x25 BCD */

        hr_bcd =((hr / 10) << 4) | (hr % 10);
        min_bcd =((min / 10) << 4) | (min % 10);
        sec_bcd =((sec / 10) << 4) | (sec % 10);

        /* Write updated values into RTC registers.*/
        write_ds1307(HOUR_ADDR, hr_bcd);
        write_ds1307(MIN_ADDR, min_bcd);
        write_ds1307(SEC_ADDR, sec_bcd);

        /*Reset variables for next entry.*/
        field = 0;
        blink = 0;
        once = 1;

        state = DASHBOARD;
        CLEAR_DISP_SCREEN;
        return;
    }
    /* Rebuild ASCII time string for display */
    time[0] = (hr / 10) + '0';
    time[1] = (hr % 10) + '0';
    time[2] = ':';
    time[3] = (min / 10) + '0';
    time[4] = (min % 10) + '0';
    time[5] = ':';
    time[6] = (sec / 10) + '0';
    time[7] = (sec % 10) + '0';
    time[8] = '\0';

    clcd_print("    SET TIME   ", LINE1(0));
    clcd_print(time, LINE2(3));

    blink++;

    // blink on 
    if(blink < 100)
    {

    }
    //blink off period
    else if(blink < 200)
    {
        if(field == 0)
        {
            clcd_print("  ", LINE2(3));
        }
       else if(field == 1)
        {
            clcd_print("  ", LINE2(6));
        }
        else if(field == 2)
        {
            clcd_print("  ", LINE2(9));
        }
    }
    else
    {
        blink = 0; // reset 
    }
}




