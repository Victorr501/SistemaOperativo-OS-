// Gestor de memoria física: reparte la RAM en marcos de 4 KiB

#ifndef PMM_H
#define PMM_H

#include <stdint.h>

#define PMM_FRAME_SIZE 4096

// Lee el mapa de memoria que dejó boot.asm. Devuelve -1 si no hay RAM utilizable.
// Debe llamarse antes de activar la paginación.
int pmm_init(void);

// Devuelve la dirección física de un marco libre, o 0 si no queda ninguno.
// El contenido del marco es indeterminado.
uint32_t pmm_alloc_frame(void);

// Libera un marco obtenido con pmm_alloc_frame()
void pmm_free_frame(uint32_t address);

uint32_t pmm_free_count(void);

#endif
