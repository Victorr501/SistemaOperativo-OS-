// Formato en disco del sistema de archivos. Solo lo usa fs.c; el resto, fs.h.
//
//   Sector 0         Superbloque
//   Sectores 1-64    Tabla de inodos: 256 inodos de 128 bytes
//   Desde el 65      Bloques de datos, de un sector cada uno

#ifndef DISKFS_H
#define DISKFS_H

#include "fs.h"

#include <stdint.h>

#define DISKFS_ROOT        0        // Inodo de la carpeta raíz, que es su propio padre
#define DISKFS_BLOCK_SIZE  512
#define DISKFS_FILE_BLOCKS (FS_MAX_CONTENT / DISKFS_BLOCK_SIZE)

typedef enum {
    INODE_FREE,
    INODE_FILE,
    INODE_DIR
} InodeType;

// Ocupa 128 bytes en disco: cambiarlo exige cambiar la versión del formato
typedef struct {
    char name[FS_MAX_NAME];
    uint32_t type;                          // InodeType
    uint32_t parent;                        // Inodo de la carpeta que lo contiene
    uint32_t size;                          // Bytes de contenido
    uint32_t blocks[DISKFS_FILE_BLOCKS];    // Sectores de datos; 0 = sin asignar
    uint8_t reserved[52];
} Inode;

typedef enum {
    MOUNT_OK,
    MOUNT_BLANK,        // Disco sin estrenar: el sector 0 está a cero
    MOUNT_UNKNOWN,      // Contiene otros datos, o un sistema de archivos dañado
    MOUNT_ERROR         // No hay disco, no se puede leer o falta memoria
} MountResult;

// Lee la tabla de inodos y comprueba que sea coherente. No modifica el disco.
MountResult diskfs_mount(void);

// Borra todo y crea un sistema de archivos vacío, ya montado.
// Esta función y las siguientes devuelven -1 si fallan.
int diskfs_format(void);

// Garantiza que todo lo escrito está en el disco y no en su caché
int diskfs_sync(void);

// Consulta un inodo, de 0 a FS_MAX_NODES - 1
const Inode *diskfs_inode(uint32_t number);

// Los cambios se escriben en disco antes de volver. name debe ser válido.
int diskfs_create(const char *name, InodeType type, uint32_t parent);
int diskfs_remove(uint32_t number);
int diskfs_write(uint32_t number, const char *data, uint32_t size);

// buffer debe tener sitio para el tamaño del archivo
int diskfs_read(uint32_t number, char *buffer);

#endif
