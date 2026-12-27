#include "tss.h"
#include "gdt.h"
#include "interrupts.h"

#define DOUBLE_FAULT_VECTOR 8
#define STACK_SIZE          4096
#define EFLAGS_RESERVED     0x2     // El bit 1 de EFLAGS siempre vale 1

typedef struct {
    uint32_t link;
    uint32_t esp0, ss0;             // Pila al entrar en el anillo 0
    uint32_t esp1, ss1;
    uint32_t esp2, ss2;
    uint32_t cr3;
    uint32_t eip, eflags;
    uint32_t eax, ecx, edx, ebx, esp, ebp, esi, edi;
    uint32_t es, cs, ss, ds, fs, gs;
    uint32_t ldt;
    uint16_t trap;
    uint16_t io_map_base;           // Fuera del límite: el anillo 3 no accede a ningún puerto
} __attribute__((packed)) Tss;

static Tss main_tss;
static Tss double_fault_tss;
static uint8_t ring0_stack[STACK_SIZE] __attribute__((aligned(16)));
static uint8_t double_fault_stack[STACK_SIZE] __attribute__((aligned(16)));

// Aquí llega la CPU con una pila nueva. Al cambiar de tarea ha guardado en main_tss los
// registros del momento del fallo, con los que se construye el marco habitual.
static void double_fault_entry(void) {
    InterruptFrame frame = {
        .gs = main_tss.gs, .fs = main_tss.fs, .es = main_tss.es, .ds = main_tss.ds,
        .edi = main_tss.edi, .esi = main_tss.esi, .ebp = main_tss.ebp, .esp = main_tss.esp,
        .ebx = main_tss.ebx, .edx = main_tss.edx, .ecx = main_tss.ecx, .eax = main_tss.eax,
        .vector = DOUBLE_FAULT_VECTOR,
        .error_code = 0,            // En un doble fallo siempre es 0
        .eip = main_tss.eip, .cs = main_tss.cs, .eflags = main_tss.eflags,
        .user_esp = main_tss.esp, .user_ss = main_tss.ss
    };

    interrupt_dispatch(&frame);

    // No hay dirección de retorno: un doble fallo no permite continuar
    for (;;) {
        __asm__ volatile("cli; hlt");
    }
}

void tss_init(void) {
    main_tss.ss0 = GDT_KERNEL_DATA;
    main_tss.esp0 = (uint32_t)(ring0_stack + STACK_SIZE);
    main_tss.io_map_base = sizeof(Tss);

    double_fault_tss.ss0 = GDT_KERNEL_DATA;
    double_fault_tss.esp0 = (uint32_t)(double_fault_stack + STACK_SIZE);
    double_fault_tss.esp = double_fault_tss.esp0;
    double_fault_tss.eip = (uint32_t)double_fault_entry;
    double_fault_tss.eflags = EFLAGS_RESERVED;
    double_fault_tss.cs = GDT_KERNEL_CODE;
    double_fault_tss.ss = GDT_KERNEL_DATA;
    double_fault_tss.ds = GDT_KERNEL_DATA;
    double_fault_tss.es = GDT_KERNEL_DATA;
    double_fault_tss.fs = GDT_KERNEL_DATA;
    double_fault_tss.gs = GDT_KERNEL_DATA;
    double_fault_tss.io_map_base = sizeof(Tss);

    gdt_set_tss(GDT_TSS, (uint32_t)&main_tss, sizeof(Tss) - 1);
    gdt_set_tss(GDT_DOUBLE_FAULT_TSS, (uint32_t)&double_fault_tss, sizeof(Tss) - 1);
    __asm__ volatile("ltr %w0" : : "r"(GDT_TSS));

    interrupts_set_task_gate(DOUBLE_FAULT_VECTOR, GDT_DOUBLE_FAULT_TSS);
}

void tss_set_esp0(uint32_t esp0) {
    main_tss.esp0 = esp0;
}

uint32_t tss_get_esp0(void) {
    return main_tss.esp0;
}

void tss_set_double_fault_cr3(uint32_t cr3) {
    double_fault_tss.cr3 = cr3;
}
