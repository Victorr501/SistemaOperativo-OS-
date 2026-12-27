// Disco ATA/IDE: lectura y escritura de sectores mediante LBA de 28 bits.
// Solo maneja el esclavo del canal primario; el maestro contiene el sistema y no se toca.

#ifndef ATA_H
#define ATA_H

#include <stdint.h>

#define ATA_SECTOR_SIZE 512

// Detecta el disco y prepara el DMA; si no es posible, se usará PIO. Necesita el
// temporizador y el heap inicializados. Devuelve -1 si no hay disco.
//
// Todas las funciones necesitan las interrupciones habilitadas y devuelven 0 si van bien
// y -1 si fallan. Las de lectura y escritura no pueden llamarse desde una interrupción.
int ata_init(void);

// Sectores del disco, o 0 si no hay
uint32_t ata_sector_count(void);

// Indica si las transferencias usan DMA (1) o PIO (0)
int ata_uses_dma(void);

int ata_read(uint32_t lba, uint32_t count, void *buffer);
int ata_write(uint32_t lba, uint32_t count, const void *buffer);

// Obliga al disco a guardar lo que conserve en su caché
int ata_flush(void);

#endif
