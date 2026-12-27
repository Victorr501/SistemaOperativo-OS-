// Tabla global de descriptores (GDT): segmentos del kernel, de usuario y de las TSS

#ifndef GDT_H
#define GDT_H

#include <stdint.h>

#define GDT_KERNEL_CODE      0x08
#define GDT_KERNEL_DATA      0x10
#define GDT_USER_CODE        0x18
#define GDT_USER_DATA        0x20
#define GDT_TSS              0x28   // TSS principal
#define GDT_DOUBLE_FAULT_TSS 0x30   // TSS de la tarea que atiende el doble fallo

// Los dos bits bajos de un selector indican el anillo desde el que se usa
#define GDT_RING3 3

// Sustituye la GDT que dejó boot.asm y recarga todos los segmentos
void gdt_init(void);

// Rellena un descriptor de TSS (GDT_TSS o GDT_DOUBLE_FAULT_TSS)
void gdt_set_tss(uint16_t selector, uint32_t base, uint32_t limit);

#endif
