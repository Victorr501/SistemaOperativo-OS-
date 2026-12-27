#include "io.h"

#define UNUSED_PORT 0x80    // Puerto de diagnóstico POST: escribir en él no tiene efecto

uint8_t inb(uint16_t port) {
    uint8_t value;

    __asm__ volatile("inb %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}

void outb(uint16_t port, uint8_t value) {
    __asm__ volatile("outb %0, %1" : : "a"(value), "Nd"(port));
}

void io_wait(void) {
    outb(UNUSED_PORT, 0);
}
