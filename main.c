/*
 * File:   main.c
 * Author: Suchithra S
 *
 * Created on 3 May, 2026, 3:55 PM
 */


#include <xc.h>
#include "main.h"

unsigned char state = DASHBOARD; // state ->flag ,default shows dashboard state
unsigned char menu_index = 0;   /* which menu item is on top line   */
unsigned char menu_cursor = 0;  /* cursor row: 0 = line1, 1 = line2 */


void init_config(void)
{
    // Initialize CLCD display
    init_clcd();
    // Initialize Matrix keypad for user input
    init_matrix_keypad();
    // Initialize ADC for speed reading
    init_adc();
    // Initialize I2C communication
    init_i2c();
    // Initialize RTC module
    init_ds1307();  
    // Initialize UART Communication
    init_uart();
}



void main(void) 
{
    unsigned char time[9]; // buffer to store formatted time (HH:MM:SS)
    unsigned int speed; // var to stores speed value
    unsigned char gear; // var to store gear(current state)
    unsigned char prev_gear=0;
    extern char spd_buff[4];
    // calling Initialization function
    init_config();
    
    while(1)
    {
        // read input switches and detect key
        unsigned char key=read_switches(STATE_CHANGE);
        
        switch(state)
        {
            case DASHBOARD:
                update_time(time);
                speed=get_speed();
                gear=get_gear(key);
                display_dashboard(time,speed,gear);
            
                /* log only on gear change */
                if(gear != prev_gear)
                {
                    write_log(time,spd_buff,gear);
                    prev_gear=gear;
                }
                
                if(key==MK_SW11)
                {
                    state=MENU; //switch to menu state 
                    menu_index=0;
                    menu_cursor=0;
                    CLEAR_DISP_SCREEN; 
                }
                break;
        
            case MENU:
                display_menu(key);
                if(key==MK_SW12)
                {
                    state=DASHBOARD; //return dashboard state
                    CLEAR_DISP_SCREEN;
                }
                break;
            
            case VIEW_LOG:
                // call view function
                view_log(key);
                
                if(key==MK_SW12)
                {
                    state=DASHBOARD; //return dashboard state
                    CLEAR_DISP_SCREEN;
                }
                break;
            
            case CLEAR_LOG:
                // call clear function
                clear_log();
                break;
                
            case DOWNLOAD:
                // call download function
                download_log();
                break;
                
            case SET_TIME:
                // call download function
                set_time(time,key);
                break;
            
            default:
                state=DASHBOARD;
                break;
        }  
    }
    return;
}
