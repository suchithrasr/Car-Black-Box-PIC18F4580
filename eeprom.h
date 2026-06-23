#ifndef EEPROM_H
#define EEPROM_H

/* I2C slave addresses */
#define EEP_SLAVE_READ		0xA1
#define EEP_SLAVE_WRITE		0xA0

#define LOG_START_ADDR  0x00
#define TIME_SIZE  8
#define SPEED_SIZE 3
//#define GEAR_SIZE 1
#define GEAR_SIZE  1
//#define RECORD_SIZE 12
#define RECORD_SIZE 13

#define MAX_RECORDS 10


/* Write one byte to external EEPROM at the given address */
void write_eeprom(unsigned char address, unsigned char data);
 
/* Read one byte from external EEPROM at the given address */
unsigned char read_eeprom (unsigned char address);

#endif