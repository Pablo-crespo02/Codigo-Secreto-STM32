#ifndef I2C_LCD_H
#define I2C_LCD_H

#include <stdint.h>

/**
 * @brief Includes the HAL driver present in the project
 */
#if __has_include("stm32f1xx_hal.h")
    #include "stm32f1xx_hal.h"
#elif __has_include("stm32f4xx_hal.h")
    #include "stm32f4xx_hal.h"
#elif __has_include("stm32c0xx_hal.h")
    #include "stm32c0xx_hal.h"
#elif __has_include("stm32g4xx_hal.h")
    #include "stm32g4xx_hal.h"
#endif

/**
 * @brief Structure to hold LCD instance information
 */
typedef struct {
    I2C_HandleTypeDef *hi2c;     // I2C handler for communication
    uint8_t address;            // I2C address of the LCD
} I2C_LCD_HandleTypeDef;

/**
 * @brief Initializes the LCD.
 * @param lcd: Pointer to the LCD handle
 */
void lcd_init(I2C_LCD_HandleTypeDef *lcd);// Inicializa el LCD en modo 4 bits, 2 lineas y sin cursor

void lcd_send_cmd(I2C_LCD_HandleTypeDef *lcd, char cmd);// Envia un byte de comando (RS=0) al LCD por I2C

void lcd_send_data(I2C_LCD_HandleTypeDef *lcd, char data);// Envia un byte de dato/caracter (RS=1) al LCD por I2C

void lcd_putchar(I2C_LCD_HandleTypeDef *lcd, char ch);// Escribe un caracter de texto terminada en '\0' en el LCD

void lcd_puts(I2C_LCD_HandleTypeDef *lcd, char *str);// Escribe una cadena de texto terminada en '\0' en el LCD

void lcd_gotoxy(I2C_LCD_HandleTypeDef *lcd, int col, int row);// Posiciona el cursor en la columna (col) y fila (row) indicadas

void lcd_clear(I2C_LCD_HandleTypeDef *lcd);// Borra toda la pantalla y devuelve el cursor al inicio

#endif /* I2C_LCD_H */
