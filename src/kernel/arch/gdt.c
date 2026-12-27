#include "gdt.h"

#define GDT_ENTRIES 7

#define ACCESS_KERNEL_CODE 0x9A     // Presente, anillo 0, ejecutable y legible
#define ACCESS_KERNEL_DATA 0x92     // Presente, anillo 0, escribible
#define ACCESS_USER_CODE   0xFA     // Como los anteriores, pero de anillo 3
#define ACCESS_USER_DATA   0xF2
#define ACCESS_TSS         0x89     // Presente, anillo 0, TSS de 32 bits disponible

#define FLAGS_FLAT 0xC              // 32 bits y límite en páginas de 4 KiB
#define FLAGS_TSS  0x0              // Límite en bytes

typedef struct {
    uint16_t limit_low;
    uint16_t base_low;
    uint8_t base_middle;
    uint8_t access;
    uint8_t flags_limit_high;       // 4 bits de opciones y 4 altos del límite
    uint8_t base_high;
} __attribute__((packed)) GdtEntry;

typedef struct {
    uint16_t limit;
    uint32_t base;
} __attribute__((packed)) GdtPointer;

// Definida en gdt_flush.asm
void gdt_flush(const GdtPointer *pointer);

static GdtEntry gdt[GDT_ENTRIES] __attribute__((aligned(8)));   // La entrada 0 debe ser nula

static void set_entry(uint16_t selector, uint32_t base, uint32_t limit, uint8_t access,
                      uint8_t flags) {
    GdtEntry *entry = &gdt[selector / sizeof(GdtEntry)];

    entry->limit_low = (uint16_t)(limit & 0xFFFF);
    entry->base_low = (uint16_t)(base & 0xFFFF);
    entry->base_middle = (uint8_t)((base >> 16) & 0xFF);
    entry->access = access;
    entry->flags_limit_high = (uint8_t)((flags << 4) | ((limit >> 16) & 0x0F));
    entry->base_high = (uint8_t)(base >> 24);
}

void gdt_init(void) {
    set_entry(GDT_KERNEL_CODE, 0, 0xFFFFF, ACCESS_KERNEL_CODE, FLAGS_FLAT);
    set_entry(GDT_KERNEL_DATA, 0, 0xFFFFF, ACCESS_KERNEL_DATA, FLAGS_FLAT);
    set_entry(GDT_USER_CODE, 0, 0xFFFFF, ACCESS_USER_CODE, FLAGS_FLAT);
    set_entry(GDT_USER_DATA, 0, 0xFFFFF, ACCESS_USER_DATA, FLAGS_FLAT);

    GdtPointer pointer;
    pointer.limit = sizeof(gdt) - 1;
    pointer.base = (uint32_t)gdt;
    gdt_flush(&pointer);
}

void gdt_set_tss(uint16_t selector, uint32_t base, uint32_t limit) {
    if (selector == GDT_TSS || selector == GDT_DOUBLE_FAULT_TSS) {
        set_entry(selector, base, limit, ACCESS_TSS, FLAGS_TSS);
    }
}
