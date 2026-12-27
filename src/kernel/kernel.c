#include "arch/interrupts.h"
#include "drivers/keyboard/keyboard.h"
#include "drivers/vga/vga.h"
#include "fs/fs.h"
#include "user/shell/shell.h"

static void print_hex(uint32_t value) {
    static const char digits[] = "0123456789ABCDEF";

    vga_print("0x", COLOR_RED_ON_BLACK);
    for (int shift = 28; shift >= 0; shift -= 4) {
        vga_put_char(digits[(value >> shift) & 0xF], COLOR_RED_ON_BLACK);
    }
}

// Muestra la excepción y detiene el sistema: el kernel no sabe recuperarse de ella
static void handle_exception(const InterruptFrame *frame) {
    vga_print("\nEXCEPCION DE LA CPU - vector ", COLOR_RED_ON_BLACK);
    print_hex(frame->vector);
    vga_print(", error ", COLOR_RED_ON_BLACK);
    print_hex(frame->error_code);
    vga_print(", EIP ", COLOR_RED_ON_BLACK);
    print_hex(frame->eip);
    vga_print("\nSistema detenido.\n", COLOR_RED_ON_BLACK);

    for (;;) {
        interrupts_disable();
        __asm__ volatile("hlt");
    }
}

void kernel_main(void) {
    vga_clear();
    vga_print("OS v0.5 - Escribe help para ver los comandos\n\n", COLOR_GREEN_ON_BLACK);

    interrupts_init();
    for (uint8_t vector = 0; vector < EXCEPTION_COUNT; vector++) {
        interrupts_register(vector, handle_exception);
    }

    fs_init();
    keyboard_init();
    interrupts_enable();

    shell_run();
}
