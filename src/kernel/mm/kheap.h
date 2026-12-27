// Memoria dinámica del kernel. No puede usarse desde un manejador de interrupción.

#ifndef KHEAP_H
#define KHEAP_H

#include <stdint.h>

// Debe llamarse después de paging_init(). Devuelve -1 si no hay memoria.
int kheap_init(void);

// Devuelven NULL si size es 0 o no hay memoria. El contenido es indeterminado y la
// dirección es virtual: para DMA hay que traducirla con paging_virt_to_phys().
void *kmalloc(uint32_t size);                               // Alineado a 16 bytes
void *kmalloc_aligned(uint32_t size, uint32_t alignment);   // alignment: potencia de 2

// Ignora NULL, los punteros que no vienen de kmalloc y los que ya se liberaron
void kfree(void *pointer);

#endif
