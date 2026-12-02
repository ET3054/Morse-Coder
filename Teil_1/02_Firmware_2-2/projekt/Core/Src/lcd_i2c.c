/*
 * lcd_i2c.c
 * HD44780-Display im 4-Bit-Modus ueber I2C-Adapter (PCF8574)
 */
#include "lcd_i2c.h"

#define PIN_RS 0x01u
#define PIN_RW 0x02u   /* immer Low, nur schreiben */
#define PIN_EN 0x04u
#define PIN_BL 0x08u

#define CMD_CLEAR        0x01u
#define CMD_ENTRY_MODE   0x06u   /* Cursor nach rechts */
#define CMD_FUNCTION_SET 0x28u   /* 4 Bit, 2 Zeilen, 5x8 Punkte */
#define CMD_DISPLAY_ON   0x0Cu   /* Display an, Cursor aus */
#define CMD_DISPLAY_BLINK 0x0Du  /* Display an, Cursor blinkt */
#define CMD_SET_CGRAM    0x40u
#define CMD_SET_DDRAM    0x80u

static I2C_HandleTypeDef *s_i2c;
static uint8_t s_addr;            /* 7-Bit-Adresse, 0 = nicht gefunden */

static void write_raw(uint8_t *buf, uint16_t len)
{
    if (s_addr == 0u) {
        return;
    }
    HAL_I2C_Master_Transmit(s_i2c, (uint16_t)(s_addr << 1), buf, len, 10);
}

/* nur oberes Halbbyte (Initialisierung) */
static void send_nibble(uint8_t upper)
{
    uint8_t v = (uint8_t)((upper & 0xF0u) | PIN_BL);
    uint8_t buf[2] = { (uint8_t)(v | PIN_EN), v };
    write_raw(buf, 2);
}

/* Byte senden, mode = 0 Befehl, PIN_RS Daten */
static void send_byte(uint8_t value, uint8_t mode)
{
    uint8_t hi = (uint8_t)((value & 0xF0u) | mode | PIN_BL);
    uint8_t lo = (uint8_t)(((value << 4) & 0xF0u) | mode | PIN_BL);
    uint8_t buf[4] = { (uint8_t)(hi | PIN_EN), hi, (uint8_t)(lo | PIN_EN), lo };
    write_raw(buf, 4);
    /* kein Delay noetig: I2C-Byte ca. 90 us, Befehl braucht 37 us */
}

HAL_StatusTypeDef lcd_init(I2C_HandleTypeDef *hi2c)
{
    s_i2c  = hi2c;
    s_addr = 0u;

    for (uint8_t a = 0x20u; a <= 0x3Fu; a++) {
        if (a > 0x27u && a < 0x38u) {
            continue;           /* keine PCF8574-Adresse */
        }
        if (HAL_I2C_IsDeviceReady(hi2c, (uint16_t)(a << 1), 2, 5) == HAL_OK) {
            s_addr = a;
            break;
        }
    }
    if (s_addr == 0u) {
        return HAL_ERROR;
    }

    /* Init nach Datenblatt: 3x 8 Bit, dann 4 Bit */
    HAL_Delay(50);
    send_nibble(0x30u); HAL_Delay(5);
    send_nibble(0x30u); HAL_Delay(1);
    send_nibble(0x30u); HAL_Delay(1);
    send_nibble(0x20u); HAL_Delay(1);

    send_byte(CMD_FUNCTION_SET, 0);
    send_byte(CMD_DISPLAY_ON, 0);
    lcd_clear();
    send_byte(CMD_ENTRY_MODE, 0);
    return HAL_OK;
}

uint8_t lcd_address(void)
{
    return s_addr;
}

void lcd_clear(void)
{
    send_byte(CMD_CLEAR, 0);
    HAL_Delay(2);               /* Clear braucht 1,52 ms */
}

void lcd_set_cursor(uint8_t col, uint8_t row)
{
    static const uint8_t row_offset[LCD_ROWS] = { 0x00u, 0x40u };
    if (row >= LCD_ROWS) {
        row = LCD_ROWS - 1u;
    }
    if (col >= LCD_COLS) {
        col = LCD_COLS - 1u;
    }
    send_byte((uint8_t)(CMD_SET_DDRAM | (row_offset[row] + col)), 0);
}

void lcd_putc(char c)
{
    send_byte((uint8_t)c, PIN_RS);
}

void lcd_print(const char *s)
{
    while (*s != '\0') {
        lcd_putc(*s++);
    }
}

void lcd_print_line(uint8_t row, const char *s)
{
    uint8_t i = 0;
    lcd_set_cursor(0, row);
    for (; i < LCD_COLS && s[i] != '\0'; i++) {
        lcd_putc(s[i]);
    }
    for (; i < LCD_COLS; i++) {
        lcd_putc(' ');
    }
}

void lcd_cursor_blink(uint8_t on)
{
    send_byte(on ? CMD_DISPLAY_BLINK : CMD_DISPLAY_ON, 0);
}

void lcd_create_char(uint8_t slot, const uint8_t rows[8])
{
    send_byte((uint8_t)(CMD_SET_CGRAM | ((slot & 0x07u) << 3)), 0);
    for (uint8_t i = 0; i < 8u; i++) {
        send_byte((uint8_t)(rows[i] & 0x1Fu), PIN_RS);
    }
    send_byte(CMD_SET_DDRAM, 0);     /* zurueck ins DDRAM */
}
