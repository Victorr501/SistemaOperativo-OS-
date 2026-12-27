#include "interrupts.h"
#include "io.h"

#include <stddef.h>

#define IDT_ENTRIES  256
#define VECTOR_COUNT (EXCEPTION_COUNT + IRQ_COUNT)

#define KERNEL_CODE_SELECTOR 0x08   // Segmento de código de la GDT que carga boot.asm
#define INTERRUPT_GATE       0x8E   // Presente, anillo 0, puerta de interrupción de 32 bits

#define PIC1_COMMAND 0x20
#define PIC1_DATA    0x21
#define PIC2_COMMAND 0xA0
#define PIC2_DATA    0xA1

#define PIC_INIT        0x11    // ICW1: inicializar en cascada y esperar ICW4
#define PIC_8086_MODE   0x01    // ICW4
#define PIC_READ_ISR    0x0B    // Consultar qué IRQ se están atendiendo
#define PIC_EOI         0x20    // Fin de interrupción
#define PIC_CASCADE_IRQ 2       // El PIC esclavo está conectado a la IRQ2 del maestro

typedef struct {
    uint16_t offset_low;
    uint16_t selector;
    uint8_t zero;
    uint8_t flags;
    uint16_t offset_high;
} __attribute__((packed)) IdtEntry;

typedef struct {
    uint16_t limit;
    uint32_t base;
} __attribute__((packed)) IdtPointer;

// Direcciones de los manejadores base, definidas en isr.asm
extern const uint32_t isr_table[VECTOR_COUNT];

// La llama isr.asm; no forma parte de la interfaz pública
void interrupt_dispatch(const InterruptFrame *frame);

static IdtEntry idt[IDT_ENTRIES];   // Las entradas a cero están marcadas como no presentes
static InterruptHandler handlers[VECTOR_COUNT];

static void idt_init(void) {
    for (int i = 0; i < VECTOR_COUNT; i++) {
        idt[i].offset_low = (uint16_t)(isr_table[i] & 0xFFFF);
        idt[i].selector = KERNEL_CODE_SELECTOR;
        idt[i].zero = 0;
        idt[i].flags = INTERRUPT_GATE;
        idt[i].offset_high = (uint16_t)(isr_table[i] >> 16);
    }

    IdtPointer pointer;
    pointer.limit = sizeof(idt) - 1;
    pointer.base = (uint32_t)idt;
    __asm__ volatile("lidt %0" : : "m"(pointer));
}

static void pic_write(uint16_t port, uint8_t value) {
    outb(port, value);
    io_wait();
}

// La BIOS deja las IRQ 0-7 en los vectores 8-15, que chocan con las excepciones de la CPU
static void pic_init(void) {
    pic_write(PIC1_COMMAND, PIC_INIT);
    pic_write(PIC2_COMMAND, PIC_INIT);
    pic_write(PIC1_DATA, IRQ_BASE);
    pic_write(PIC2_DATA, IRQ_BASE + 8);
    pic_write(PIC1_DATA, 1 << PIC_CASCADE_IRQ);
    pic_write(PIC2_DATA, PIC_CASCADE_IRQ);
    pic_write(PIC1_DATA, PIC_8086_MODE);
    pic_write(PIC2_DATA, PIC_8086_MODE);

    // Enmascarar todo: cada driver activa la IRQ que sepa atender
    pic_write(PIC1_DATA, 0xFF);
    pic_write(PIC2_DATA, 0xFF);
}

// El PIC puede señalar la IRQ 7 o la 15 sin que ningún dispositivo la haya pedido
static int irq_is_spurious(uint32_t irq) {
    if (irq != 7 && irq != 15) {
        return 0;
    }

    uint16_t port = irq == 7 ? PIC1_COMMAND : PIC2_COMMAND;
    outb(port, PIC_READ_ISR);
    return (inb(port) & 0x80) == 0;
}

static void irq_dispatch(const InterruptFrame *frame) {
    uint32_t irq = frame->vector - IRQ_BASE;

    if (irq_is_spurious(irq)) {
        // El maestro sí ha atendido de verdad la señal del esclavo
        if (irq == 15) {
            outb(PIC1_COMMAND, PIC_EOI);
        }
        return;
    }

    if (handlers[frame->vector] != NULL) {
        handlers[frame->vector](frame);
    }

    if (irq >= 8) {
        outb(PIC2_COMMAND, PIC_EOI);
    }
    outb(PIC1_COMMAND, PIC_EOI);
}

void interrupt_dispatch(const InterruptFrame *frame) {
    if (frame->vector >= IRQ_BASE) {
        irq_dispatch(frame);
        return;
    }

    if (handlers[frame->vector] != NULL) {
        handlers[frame->vector](frame);
        return;
    }

    // Volver repetiría la misma excepción sin fin
    for (;;) {
        __asm__ volatile("cli; hlt");
    }
}

void interrupts_init(void) {
    idt_init();
    pic_init();
}

void interrupts_register(uint8_t vector, InterruptHandler handler) {
    if (vector < VECTOR_COUNT) {
        handlers[vector] = handler;
    }
}

void irq_unmask(uint8_t irq) {
    if (irq >= IRQ_COUNT) {
        return;
    }

    if (irq >= 8) {
        outb(PIC2_DATA, (uint8_t)(inb(PIC2_DATA) & ~(1 << (irq - 8))));
        irq = PIC_CASCADE_IRQ;      // Sin ella no llega ninguna IRQ del esclavo
    }
    outb(PIC1_DATA, (uint8_t)(inb(PIC1_DATA) & ~(1 << irq)));
}

void interrupts_enable(void) {
    __asm__ volatile("sti" : : : "memory");
}

void interrupts_disable(void) {
    __asm__ volatile("cli" : : : "memory");
}

void interrupts_wait(void) {
    // sti no surte efecto hasta después de la instrucción siguiente: entre ambas no
    // puede colarse ninguna interrupción
    __asm__ volatile("sti; hlt" : : : "memory");
}
