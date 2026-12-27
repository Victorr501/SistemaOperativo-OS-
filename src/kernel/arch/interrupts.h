// Interrupciones: tabla IDT, controlador PIC (8259) y registro de manejadores

#ifndef INTERRUPTS_H
#define INTERRUPTS_H

#include <stdint.h>

#define EXCEPTION_COUNT 32  // Los vectores 0-31 son excepciones de la CPU
#define IRQ_BASE        32  // La IRQ n llega por el vector IRQ_BASE + n
#define IRQ_COUNT       16

// Estado guardado en la pila. El orden debe coincidir con isr.asm.
typedef struct {
    uint32_t edi, esi, ebp, esp, ebx, edx, ecx, eax;    // Guardados por pusha
    uint32_t vector;
    uint32_t error_code;                                // 0 si la CPU no aporta ninguno
    uint32_t eip, cs, eflags;                           // Guardados por la CPU
} InterruptFrame;

typedef void (*InterruptHandler)(const InterruptFrame *frame);

// Carga la IDT y remapea el PIC con todas las IRQ enmascaradas.
// No habilita las interrupciones: para eso está interrupts_enable().
void interrupts_init(void);

// Asocia una función a un vector (0-47). El manejador se ejecuta con las interrupciones
// deshabilitadas. Una excepción sin manejador detiene la CPU.
void interrupts_register(uint8_t vector, InterruptHandler handler);

// Permite que llegue una IRQ (0-15)
void irq_unmask(uint8_t irq);

void interrupts_enable(void);
void interrupts_disable(void);

// Habilita las interrupciones y duerme la CPU hasta la siguiente. Si se llama con las
// interrupciones deshabilitadas, no puede perderse ninguna antes de dormir.
void interrupts_wait(void);

#endif
