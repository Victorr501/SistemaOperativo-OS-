#include "drivers/vga/vga.h"

void kernel_main(void) {
    vga_clear();
    vga_print("OS v0.2 - Kernel en C activo (32 bits)!\n", COLOR_GREEN_ON_BLACK);
    vga_print("Pantalla VGA limpia y funcionando correctamente.\n", COLOR_WHITE_ON_BLACK);
}