// Es la que se encarga de controlar todo el tema de la pantalla

#ifndef VGA_H
#define VGA_H

#include <stdint.h>

#define VGA_ADDRESS 0xB8000
#define VGA_WIDTH   80
#define VGA_HEIGHT  25

#define COLOR_WHITE_ON_BLACK 0x0F
#define COLOR_GREEN_ON_BLACK 0x0A
#define COLOR_RED_ON_BLACK   0x0C

void vga_clear(void);

// '\n' salta de línea y '\b' borra el carácter anterior
void vga_put_char(char c, uint8_t color);
void vga_print(const char *str, uint8_t color);

#endif