// Paginación: traduce las direcciones virtuales que usa la CPU a direcciones de la RAM

#ifndef PAGING_H
#define PAGING_H

#include <stdint.h>

#define PAGE_SIZE     4096
#define PAGE_WRITABLE 0x2
#define PAGE_USER     0x4   // Accesible desde el anillo 3

// Hace identity mapping de los primeros 4 MiB, salvo la página de guarda de la pila, y
// activa la paginación. Debe llamarse después de pmm_init() y tss_init().
// Devuelve -1 si no hay memoria.
int paging_init(void);

// Asocia una página virtual a un marco físico. Ambas direcciones deben ser múltiplos de
// PAGE_SIZE. Devuelve -1 si la página ya está en uso o no hay memoria para la tabla.
int paging_map(uint32_t virt_addr, uint32_t phys_addr, uint32_t flags);

// Deja la página sin mapear. No libera su marco.
void paging_unmap(uint32_t virt_addr);

// Como las dos anteriores, pero pidiendo y devolviendo el marco al PMM
int paging_alloc_page(uint32_t virt_addr, uint32_t flags);
void paging_free_page(uint32_t virt_addr);

// Reserva una pila para una tarea, con una página de guarda debajo. Devuelve la dirección
// de su extremo superior, o 0 si no hay sitio. Las pilas no se liberan: proc las reutiliza.
uint32_t paging_alloc_stack(void);

// Dirección física real, necesaria para los dispositivos que usan DMA: acceden a la RAM
// sin pasar por la MMU. Devuelve 0 si la dirección no está mapeada.
uint32_t paging_virt_to_phys(uint32_t virt_addr);

// Dirección física del Page Directory actual (CR3)
uint32_t paging_current_directory(void);
void paging_switch_directory(uint32_t directory);

// Dirección que provocó el último fallo de página (CR2)
uint32_t paging_fault_address(void);

#endif
