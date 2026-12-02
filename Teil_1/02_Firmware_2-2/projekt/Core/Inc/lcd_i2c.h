/*
 * lcd_i2c.h
 * 16x2-LCD (HD44780) mit I2C-Adapter PCF8574
 * P0 = RS, P1 = RW, P2 = E, P3 = Beleuchtung, P4..P7 = D4..D7
 */
#ifndef LCD_I2C_H
#define LCD_I2C_H

#include "main.h"
#include <stdint.h>

#define LCD_COLS 16
#define LCD_ROWS 2

/* sucht den Adapter (0x20-0x27, 0x38-0x3F) und initialisiert das LCD */
HAL_StatusTypeDef lcd_init(I2C_HandleTypeDef *hi2c);

/* 7-Bit-Adresse, 0 = nicht gefunden */
uint8_t lcd_address(void);

void lcd_clear(void);
void lcd_set_cursor(uint8_t col, uint8_t row);
void lcd_putc(char c);
void lcd_print(const char *s);

/* ganze Zeile schreiben, Rest mit Leerzeichen */
void lcd_print_line(uint8_t row, const char *s);

/* blinkender Cursor an/aus */
void lcd_cursor_blink(uint8_t on);

/* eigenes Zeichen in CGRAM 0..7 ablegen, ausgeben mit 0x08..0x0F
 * (0x00 geht in C-Strings nicht) */
void lcd_create_char(uint8_t slot, const uint8_t rows[8]);

#endif /* LCD_I2C_H */
