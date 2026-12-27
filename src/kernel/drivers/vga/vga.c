#include "vga.h"
#include "arch/io.h"

#define CRTC_INDEX_PORT  0x3D4
#define CRTC_DATA_PORT   0x3D5
#define CRTC_CURSOR_HIGH 0x0E
#define CRTC_CURSOR_LOW  0x0F

static volatile uint16_t *const vga_buffer = (volatile uint16_t *)VGA_ADDRESS;
static int cursor_x = 0;
static int cursor_y = 0;

static uint16_t vga_entry(char c, uint8_t color) {
    return (uint16_t)c | ((uint16_t)color << 8);
}

// Coloca el cursor parpadeante donde se escribirá el siguiente carácter
static void vga_update_cursor(void) {
    uint16_t position = (uint16_t)(cursor_y * VGA_WIDTH + cursor_x);

    outb(CRTC_INDEX_PORT, CRTC_CURSOR_HIGH);
    outb(CRTC_DATA_PORT, (uint8_t)(position >> 8));
    outb(CRTC_INDEX_PORT, CRTC_CURSOR_LOW);
    outb(CRTC_DATA_PORT, (uint8_t)(position & 0xFF));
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
    vga_update_cursor();
}

static void vga_backspace(uint8_t color) {
    if (cursor_x > 0) {
        cursor_x--;
    } else if (cursor_y > 0) {
        // El texto venía de la fila anterior
        cursor_x = VGA_WIDTH - 1;
        cursor_y--;
    } else {
        return;
    }

    vga_buffer[cursor_y * VGA_WIDTH + cursor_x] = vga_entry(' ', color);
}

// Escribe sin mover el cursor de hardware
static void vga_write_char(char c, uint8_t color) {
    if (c == '\b') {
        vga_backspace(color);
        return;
    }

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

void vga_put_char(char c, uint8_t color) {
    vga_write_char(c, color);
    vga_update_cursor();
}

void vga_print(const char *str, uint8_t color) {
    for (int i = 0; str[i] != '\0'; i++) {
        vga_write_char(str[i], color);
    }
    vga_update_cursor();
}