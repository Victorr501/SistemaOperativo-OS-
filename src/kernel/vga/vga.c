#include "vga.h"

static volatile uint16_t *const vga_buffer = (volatile uint16_t *)VGA_ADDRESS;
static int cursor_x = 0;
static int cursor_y = 0;

static uint16_t vga_entry(char c, uint8_t color) {
    return (uint16_t)c | ((uint16_t)color << 8);
}

static void vga_scroll(void) {
    if (cursor_y < VGA_HEIGHT) {
        return;
    }

    for (int y = 0; y < VGA_HEIGHT - 1; y++) {
        for (int x = 0; x < VGA_WIDTH; x++) {
            vga_buffer[y * VGA_WIDTH + x] = vga_buffer[(y + 1) * VGA_WIDTH + x];
        }
    }

    for (int x = 0; x < VGA_WIDTH; x++) {
        vga_buffer[(VGA_HEIGHT - 1) * VGA_WIDTH + x] = vga_entry(' ', COLOR_WHITE_ON_BLACK);
    }

    cursor_y = VGA_HEIGHT - 1;
}

void vga_clear(void) {
    for (int i = 0; i < VGA_WIDTH * VGA_HEIGHT; i++) {
        vga_buffer[i] = vga_entry(' ', COLOR_WHITE_ON_BLACK);
    }
    cursor_x = 0;
    cursor_y = 0;
}

void vga_put_char(char c, uint8_t color) {
    if (c == '\n') {
        cursor_x = 0;
        cursor_y++;
        vga_scroll();
        return;
    }

    vga_buffer[cursor_y * VGA_WIDTH + cursor_x] = vga_entry(c, color);
    cursor_x++;

    if (cursor_x >= VGA_WIDTH) {
        cursor_x = 0;
        cursor_y++;
        vga_scroll();
    }
}

void vga_print(const char *str, uint8_t color) {
    for (int i = 0; str[i] != '\0'; i++) {
        vga_put_char(str[i], color);
    }
}