/*
 * File:   dashboard.c
 * Author: Suchithra S
 *
 * Created on 3 May, 2026, 4:02 PM
 */

#include <xc.h>
#include "main.h"

char spd_buff[4];
const char*gear_str[8]={"GN","G1","G2","G3","G4","G5","GR","_C"};


// ---------- TIME ----------
void update_time(unsigned char *time)
{
    unsigned char clock_reg[3];

    clock_reg[0] = read_ds1307(HOUR_ADDR);
    clock_reg[1] = read_ds1307(MIN_ADDR);
    clock_reg[2] = read_ds1307(SEC_ADDR);

    if (clock_reg[0] & 0x40) //12 hr based on 6th bit 1 or 0
    {
        time[0] = '0' + ((clock_reg[0] >> 4) & 0x01);
        time[1] = '0' + (clock_reg[0] & 0x0F);
    }
    else //24 hr
    {
        time[0] = '0' + ((clock_reg[0] >> 4) & 0x03);
        time[1] = '0' + (clock_reg[0] & 0x0F);
    }

    time[2] = ':';
    time[3] = '0' + ((clock_reg[1] >> 4) & 0x0F);
    time[4] = '0' + (clock_reg[1] & 0x0F);
    time[5] = ':';
    time[6] = '0' + ((clock_reg[2] >> 4) & 0x0F);
    time[7] = '0' + (clock_reg[2] & 0x0F);
    time[8] = '\0';
}

//-------- SPEED -------------------
unsigned int get_speed(void)
{
     unsigned int adc_value=read_adc(CHANNEL4);
     return (adc_value)/10.23; //(adc_value*100)/1023  
}

//---------- GEAR --------------------
unsigned char get_gear(unsigned char key)
{
    //key = read_switches(STATE_CHANGE);
    static unsigned char gear_index = 0;

    if(key == MK_SW5)   // crash/collision
    {
        gear_index = 7;
    }
    else if(key == MK_SW3)   // increment
    {
        if(gear_index == 7)
        {
            gear_index = 0;   // reset to neutral
        }
        else if(gear_index < 6)
        {
            gear_index++;
        }
    }
    else if(key == MK_SW4)   // decrement
    {
        if(gear_index == 7)
        {
            gear_index = 0;   // also reset if needed
        }
        else if(gear_index > 0)
        {
            gear_index--;
        }
    }

    return gear_index;
}


/* ---------- DISPLAY ----------
 *         "TIME     SPD GR"   (LINE1)
 *         "HH:MM:SS sss GN"   (LINE2)
 *          0        9   13
 */
void display_dashboard(unsigned char *time, unsigned int speed, unsigned char gear)
{
    clcd_print("TIME     SPD GR", LINE1(0));
    clcd_print(time, LINE2(0));

    
    spd_buff[0] = (speed / 100) + '0';
    spd_buff[1] = (speed / 10 % 10) + '0';
    spd_buff[2] = (speed % 10) + '0';
    spd_buff[3] = '\0';
    clcd_print(spd_buff, LINE2(9));
    
     //clcd_putch(gear+'0', LINE2(14)); //01234567
    clcd_putch(gear_str[gear][0], LINE2(13));
    clcd_putch(gear_str[gear][1], LINE2(14));
}
 