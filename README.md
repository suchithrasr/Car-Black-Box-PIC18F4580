# Car Black Box — PIC18F4580

A vehicle event data recorder built on PIC18F4580. It continuously tracks speed, gear position, and time on a live dashboard, and automatically logs an event to external EEPROM whenever the gear changes — similar in concept to an automotive black box / event data recorder (EDR).

## Features

- **Live Dashboard** — displays current time (from DS1307 RTC), speed, and gear on a 16x2 CLCD, refreshed continuously in the main loop
- **Event-Triggered EEPROM Logging** — a new record is written only when the gear value changes (not on a timer), so the limited EEPROM capacity is used for meaningful events rather than constant polling
- **4-Option Menu System** — View Log / Clear Log / Download / Set Time, navigated via matrix keypad with a scrolling cursor across two CLCD lines
- **View Log** — steps through up to 10 stored records on the CLCD, re-reading each record from EEPROM on demand
- **Download Log** — transmits all stored records over UART as formatted text, viewable on a PC terminal (e.g. Tera Term)
- **Set Time** — edits RTC hours/minutes/seconds directly from the keypad, with a blinking cursor on the field being edited, written back to DS1307 in BCD format
- **Clear Log** — resets the log write pointer and record counter for a fresh logging cycle

## My Implementation

The firmware is built as a **state machine** with six states: `DASHBOARD`, `MENU`, `VIEW_LOG`, `CLEAR_LOG`, `DOWNLOAD`, `SET_TIME`. The main loop reads the keypad every cycle and dispatches to the current state's handler — this keeps each screen's logic self-contained in its own function rather than one large tangled main().

**Dashboard loop (default state):**
1. Read time from DS1307 over I2C
2. Read speed via ADC, mapped from raw 10-bit value to a 0–100 km/h figure
3. Read gear via keypad (increment/decrement/reverse) and update gear index
4. Push all three values to the CLCD
5. Compare current gear to previous gear — if changed, call `write_log()` to store a new EEPROM record and update `prev_gear`

**Log record layout** — 12 bytes per record: 8 bytes time string (`"HH:MM:SS"`), 3 bytes speed string, 1 byte gear index (value 0–7, mapped to display character N/1/2/3/4/5/R/C via `gear_char[]`). Records are written sequentially in external I2C EEPROM (slave address `0xA0` write / `0xA1` read) starting at address `0x00`, capped at 10 records (`MAX_RECORDS`). `write_eeprom()`/`read_eeprom()` in `eeprom.c` handle single-byte I2C transactions on top of the bus driver in `i2c.c`.

**Menu navigation** — `display_menu()` tracks two variables: `menu_index` (which item is on the top line) and `menu_cursor` (which row, 0 or 1, the `*` cursor is on). SW1/SW2 scroll, SW11 selects the highlighted item by computing `menu_index + menu_cursor`, SW12 returns to the dashboard from any sub-screen.

**Set Time** — reads the current RTC time once on entry (`once` flag prevents re-reading every loop), lets the user cycle between hour/minute/second fields with SW2 and increment the active field with SW1, blinks the active field by alternating display/blank every ~100 loop iterations, and on SW12 converts the edited decimal values to BCD (`((val/10)<<4) | (val%10)`) before writing them to the DS1307 registers — DS1307 stores time natively in BCD, not plain binary.

## Hardware Used

| Component | Role |
|---|---|
| PIC18F4580 | Main microcontroller |
| DS1307 RTC | Real-time clock, I2C (slave address 0x68) |
| External EEPROM (I2C, 0xA0/0xA1) | Persistent log storage |
| 16x2 Character LCD | Dashboard + menu display |
| Matrix Keypad | User input (gear control, menu navigation) |
| ADC channel | Speed sensor input |
| UART (to PC) | Log download via serial terminal |

RTC and EEPROM are both external ICs sharing the same I2C bus (SDA/SCL) on the PIC, distinguished by their separate slave addresses.

## File Structure

```
Car_Black_Box.X/
├── main.c / main.h        — state machine, init, main loop
├── dashboard.c             — Dashboard state: update_time, get_speed, get_gear, display_dashboard
├── eeprom.c / eeprom.h     — low-level EEPROM byte read/write over I2C
├── menu.c           — menu UI, write_log, view_log, clear_log, download_log, set_time
├── ds1307.c / ds1307.h     — RTC read/write, BCD conversion
├── i2c.c / i2c.h           — I2C bus driver (start/stop/read/write/ack)
├── adc.c / adc.h           — speed sensor ADC reading
├── matrix.c / matrix.h      — keypad scanning and debouncing
├── uart.c / uart.h         — UART transmit for log download
├── clcd.c / clcd.h         — character LCD driver
```

## Known Limitation (Honest Note)

`clear_log()` currently resets the internal log index and write pointer rather than physically overwriting EEPROM bytes — a true byte-level erase loop exists in the code but is currently commented out. Functionally this works fine (new logs simply overwrite old ones from address 0 onward), but it is not a secure wipe of EEPROM contents.

## Tools Used

- MPLAB X IDE
- XC8 Compiler

## Author

Suchithra S — B.E. Electronics and Communication Engineering
Built as part of the Advanced Embedded Systems Program at Emertxe Information Technologies
