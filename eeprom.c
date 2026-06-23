/*
 * File:   eeprom.c
 * Author: Suchithra S
 *
 * Created on 4 May, 2026, 12:06 PM
 */


#include <xc.h>
#include "eeprom.h"
#include "i2c.h"

void write_eeprom(unsigned char address, unsigned char data)
{
	i2c_start();
	i2c_write(EEP_SLAVE_WRITE);   /* select EEPROM for write          */
    i2c_write(address);            /* set target byte address          */
    i2c_write(data);               /* write the byte                   */
	i2c_stop();
    // add blocking delay 
    for(volatile unsigned int delay=25000;delay--; );
}

unsigned char read_eeprom(unsigned char address)
{
	unsigned char data;

	i2c_start();
	i2c_write(EEP_SLAVE_WRITE);   /* dummy write to set address       */
    i2c_write(address);
    i2c_rep_start();               /* repeated start for read          */
    i2c_write(EEP_SLAVE_READ);    /* select EEPROM for read           */
    data = i2c_read();             /* read the byte (NACK)             */
	i2c_stop();

	return data;
}

