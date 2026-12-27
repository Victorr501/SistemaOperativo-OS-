// Task State Segment: pila del kernel al venir de anillo 3 y pila propia para el doble fallo

#ifndef TSS_H
#define TSS_H

#include <stdint.h>

// Debe llamarse después de gdt_init() e interrupts_init()
void tss_init(void);

// Pila que usará la CPU cuando una interrupción llegue desde el anillo 3
void tss_set_esp0(uint32_t esp0);
uint32_t tss_get_esp0(void);

// Page Directory con el que se atenderá un doble fallo. Lo indica mm al activar la paginación.
void tss_set_double_fault_cr3(uint32_t cr3);

#endif
