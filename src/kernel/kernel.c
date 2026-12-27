#include "arch/gdt.h"
#include "arch/interrupts.h"
#include "arch/tss.h"
#include "drivers/disk/ata.h"
#include "drivers/keyboard/keyboard.h"
#include "drivers/timer/timer.h"
#include "drivers/vga/vga.h"
#include "fs/fs.h"
#include "mm/kheap.h"
#include "mm/paging.h"
#include "mm/pmm.h"
#include "proc/proc.h"
#include "user/shell/shell.h"

#define DOUBLE_FAULT_VECTOR 8
#define PAGE_FAULT_VECTOR   14

static void print_hex(uint32_t value) {
    static const char digits[] = "0123456789ABCDEF";

    vga_print("0x", COLOR_RED_ON_BLACK);
    for (int shift = 28; shift >= 0; shift -= 4) {
        vga_put_char(digits[(value >> shift) & 0xF], COLOR_RED_ON_BLACK);
    }
}

static void halt(void) {
    vga_print("\nSistema detenido.\n", COLOR_RED_ON_BLACK);

    for (;;) {
        interrupts_disable();
        __asm__ volatile("hlt");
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

    // La dirección que se intentó usar. Si la pila se desborda, la CPU no puede apilar el
    // fallo de página y lo convierte en un doble fallo, pero CR2 la conserva.
    if (frame->vector == PAGE_FAULT_VECTOR || frame->vector == DOUBLE_FAULT_VECTOR) {
        vga_print(", CR2 ", COLOR_RED_ON_BLACK);
        print_hex(paging_fault_address());
    }
    if (frame->vector == PAGE_FAULT_VECTOR) {
        vga_print("\nFallo de pagina: acceso a memoria no permitido", COLOR_RED_ON_BLACK);
    }
    if (frame->vector == DOUBLE_FAULT_VECTOR) {
        vga_print("\nDoble fallo: posible desbordamiento de pila, ESP ", COLOR_RED_ON_BLACK);
        print_hex(frame->esp);
    }

    halt();
}

// Sin memoria no se puede continuar
static void require(int result, const char *message) {
    if (result != 0) {
        vga_print(message, COLOR_RED_ON_BLACK);
        halt();
    }
}



void kernel_main(void) {
    vga_clear();
    vga_print("OS v0.6 - Escribe help para ver los comandos\n\n", COLOR_GREEN_ON_BLACK);

    gdt_init();
    interrupts_init();
    tss_init();
    for (uint8_t vector = 0; vector < EXCEPTION_COUNT; vector++) {
        interrupts_register(vector, handle_exception);
    }

    require(pmm_init(), "No se ha encontrado memoria RAM utilizable");
    require(paging_init(), "No hay memoria para la paginacion");
    require(kheap_init(), "No hay memoria para el heap del kernel");

    timer_init();
    keyboard_init();
    interrupts_enable();

    // El disco necesita la IRQ14 y el temporizador, así que va después de habilitarlas.
    // Si no hay disco, fs_init() avisa y el resto del sistema funciona igual.
    ata_init();
    fs_init();
    proc_init();


    shell_run();
}
