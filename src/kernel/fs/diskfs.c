#include "diskfs.h"
#include "drivers/disk/ata.h"
#include "lib/string.h"
#include "mm/kheap.h"

#include <stddef.h>

#define DISKFS_MAGIC   0x5346534F       // "OSFS" leído byte a byte
#define DISKFS_VERSION 1

#define SUPERBLOCK_SECTOR 0
#define TABLE_START       1
#define TABLE_BYTES       (FS_MAX_NODES * sizeof(Inode))
#define TABLE_SECTORS     (TABLE_BYTES / ATA_SECTOR_SIZE)
#define DATA_START        (TABLE_START + TABLE_SECTORS)
#define INODES_PER_SECTOR (ATA_SECTOR_SIZE / sizeof(Inode))

#define MAX_SECTORS 0x1000000           // 8 GiB: limita la memoria del mapa de bloques

typedef struct {
    uint32_t magic;
    uint32_t version;
    uint32_t total_sectors;
    uint32_t inode_count;
    uint32_t data_start;                // Primer sector de datos
    uint32_t data_blocks;
    uint8_t reserved[488];
} Superblock;

_Static_assert(sizeof(Inode) == 128, "El inodo debe ocupar 128 bytes");
_Static_assert(sizeof(Superblock) == ATA_SECTOR_SIZE, "El superbloque debe ocupar un sector");
_Static_assert(DISKFS_BLOCK_SIZE == ATA_SECTOR_SIZE, "Un bloque es un sector");

static Inode *inodes = NULL;            // Copia en RAM de toda la tabla
static uint8_t *block_map = NULL;       // Un bit por sector: 1 = ocupado. No está en disco.
static uint32_t total_sectors = 0;

static int is_block_used(uint32_t sector) {
    return (block_map[sector / 8] >> (sector % 8)) & 1;
}

static void set_block(uint32_t sector, int used) {
    if (used) {
        block_map[sector / 8] |= (uint8_t)(1 << (sector % 8));
    } else {
        block_map[sector / 8] &= (uint8_t)~(1 << (sector % 8));
    }
}

static uint32_t blocks_for(uint32_t size) {
    return (size + DISKFS_BLOCK_SIZE - 1) / DISKFS_BLOCK_SIZE;
}

// Sectores del disco que puede aprovechar el sistema de archivos
static uint32_t usable_sectors(void) {
    uint32_t sectors = ata_sector_count();

    return sectors < MAX_SECTORS ? sectors : MAX_SECTORS;
}

// Reserva la tabla y un mapa de bloques vacío para un disco de sectors sectores
static int prepare_memory(uint32_t sectors) {
    if (inodes == NULL) {
        inodes = kmalloc(TABLE_BYTES);
    }

    kfree(block_map);
    block_map = kmalloc(sectors / 8 + 1);
    if (inodes == NULL || block_map == NULL) {
        return -1;
    }

    memset(block_map, 0, sectors / 8 + 1);
    total_sectors = sectors;
    return 0;
}

static int is_superblock_valid(const Superblock *super) {
    return super->magic == DISKFS_MAGIC && super->version == DISKFS_VERSION &&
           super->inode_count == FS_MAX_NODES && super->data_start == DATA_START &&
           super->total_sectors > DATA_START && super->total_sectors <= usable_sectors() &&
           super->data_blocks == super->total_sectors - DATA_START;
}

static int is_blank(const uint8_t *sector) {
    for (uint32_t i = 0; i < ATA_SECTOR_SIZE; i++) {
        if (sector[i] != 0) {
            return 0;
        }
    }

    return 1;
}

// Comprueba que subiendo por las carpetas se llega a la raíz, sin ciclos
static int reaches_root(uint32_t number) {
    for (uint32_t steps = 0; steps < FS_MAX_NODES; steps++) {
        if (number == DISKFS_ROOT) {
            return 1;
        }

        number = inodes[number].parent;
        if (number >= FS_MAX_NODES || inodes[number].type != INODE_DIR) {
            return 0;
        }
    }

    return 0;
}

// Valida un inodo leído del disco y marca sus bloques como ocupados
static int load_inode(uint32_t number) {
    const Inode *inode = &inodes[number];

    if (inode->type == INODE_FREE) {
        return number != DISKFS_ROOT;
    }
    if (inode->type != INODE_FILE && inode->type != INODE_DIR) {
        return 0;
    }
    if (inode->name[0] == '\0' || inode->name[FS_MAX_NAME - 1] != '\0' ||
        !reaches_root(number)) {
        return 0;
    }
    if (inode->size > (inode->type == INODE_FILE ? FS_MAX_CONTENT : 0)) {
        return 0;
    }

    for (uint32_t i = 0; i < blocks_for(inode->size); i++) {
        uint32_t sector = inode->blocks[i];

        // Un bloque ya ocupado pertenecería a dos archivos
        if (sector < DATA_START || sector >= total_sectors || is_block_used(sector)) {
            return 0;
        }
        set_block(sector, 1);
    }

    return 1;
}

MountResult diskfs_mount(void) {
    Superblock super;

    if (ata_read(SUPERBLOCK_SECTOR, 1, &super) != 0) {
        return MOUNT_ERROR;
    }
    if (is_blank((const uint8_t *)&super)) {
        return MOUNT_BLANK;
    }
    if (!is_superblock_valid(&super)) {
        return MOUNT_UNKNOWN;
    }

    if (prepare_memory(super.total_sectors) != 0 ||
        ata_read(TABLE_START, TABLE_SECTORS, inodes) != 0) {
        return MOUNT_ERROR;
    }

    if (inodes[DISKFS_ROOT].type != INODE_DIR) {
        return MOUNT_UNKNOWN;
    }
    for (uint32_t i = 0; i < FS_MAX_NODES; i++) {
        if (!load_inode(i)) {
            return MOUNT_UNKNOWN;
        }
    }

    return MOUNT_OK;
}

int diskfs_format(void) {
    Superblock super;
    uint32_t sectors = usable_sectors();

    if (sectors <= DATA_START || prepare_memory(sectors) != 0) {
        return -1;
    }

    memset(inodes, 0, TABLE_BYTES);
    strcpy(inodes[DISKFS_ROOT].name, "/");
    inodes[DISKFS_ROOT].type = INODE_DIR;
    inodes[DISKFS_ROOT].parent = DISKFS_ROOT;

    // El superbloque se borra primero y se escribe al final: si se corta la luz entre
    // medias, el disco parece sin estrenar en lugar de quedar a medio formatear
    memset(&super, 0, sizeof(super));
    if (ata_write(SUPERBLOCK_SECTOR, 1, &super) != 0 || ata_flush() != 0 ||
        ata_write(TABLE_START, TABLE_SECTORS, inodes) != 0 || ata_flush() != 0) {
        return -1;
    }

    super.magic = DISKFS_MAGIC;
    super.version = DISKFS_VERSION;
    super.total_sectors = sectors;
    super.inode_count = FS_MAX_NODES;
    super.data_start = DATA_START;
    super.data_blocks = sectors - DATA_START;
    if (ata_write(SUPERBLOCK_SECTOR, 1, &super) != 0) {
        return -1;
    }

    return ata_flush();
}

int diskfs_sync(void) {
    return ata_flush();
}

const Inode *diskfs_inode(uint32_t number) {
    return &inodes[number];
}

// Sustituye un inodo en RAM y en disco. Si falla, la RAM conserva el anterior.
static int store_inode(uint32_t number, const Inode *inode) {
    uint32_t group = number / INODES_PER_SECTOR;
    Inode previous = inodes[number];

    inodes[number] = *inode;
    if (ata_write(TABLE_START + group, 1, &inodes[group * INODES_PER_SECTOR]) != 0 ||
        ata_flush() != 0) {
        inodes[number] = previous;
        return -1;
    }

    return 0;
}

static void release_blocks(const Inode *inode) {
    for (uint32_t i = 0; i < blocks_for(inode->size); i++) {
        set_block(inode->blocks[i], 0);
    }
}

// Asigna a inode los bloques que necesita según su tamaño
static int assign_blocks(Inode *inode) {
    uint32_t needed = blocks_for(inode->size);
    uint32_t found = 0;

    for (uint32_t sector = DATA_START; sector < total_sectors && found < needed; sector++) {
        if (!is_block_used(sector)) {
            inode->blocks[found] = sector;
            found++;
        }
    }
    if (found < needed) {
        return -1;
    }

    for (uint32_t i = 0; i < needed; i++) {
        set_block(inode->blocks[i], 1);
    }
    return 0;
}

static int write_blocks(const Inode *inode, const char *data) {
    uint8_t block[DISKFS_BLOCK_SIZE];

    for (uint32_t i = 0; i < blocks_for(inode->size); i++) {
        uint32_t offset = i * DISKFS_BLOCK_SIZE;
        uint32_t bytes = inode->size - offset;

        if (bytes > DISKFS_BLOCK_SIZE) {
            bytes = DISKFS_BLOCK_SIZE;
        }

        memset(block, 0, sizeof(block));
        memcpy(block, data + offset, bytes);
        if (ata_write(inode->blocks[i], 1, block) != 0) {
            return -1;
        }
    }

    return ata_flush();
}

int diskfs_create(const char *name, InodeType type, uint32_t parent) {
    for (uint32_t i = 0; i < FS_MAX_NODES; i++) {
        if (inodes[i].type != INODE_FREE) {
            continue;
        }

        Inode inode;
        memset(&inode, 0, sizeof(inode));
        strcpy(inode.name, name);
        inode.type = type;
        inode.parent = parent;
        return store_inode(i, &inode);
    }

    return -1;
}

int diskfs_remove(uint32_t number) {
    Inode previous = inodes[number];
    Inode empty;

    memset(&empty, 0, sizeof(empty));
    if (store_inode(number, &empty) != 0) {
        return -1;
    }

    release_blocks(&previous);
    return 0;
}

int diskfs_write(uint32_t number, const char *data, uint32_t size) {
    Inode previous = inodes[number];
    Inode updated = previous;

    if (size > FS_MAX_CONTENT) {
        return -1;
    }

    // El contenido nuevo va a otros bloques. Hasta que se escribe el inodo, el disco
    // conserva la versión anterior completa.
    memset(updated.blocks, 0, sizeof(updated.blocks));
    updated.size = size;
    if (assign_blocks(&updated) != 0) {
        return -1;
    }

    if (write_blocks(&updated, data) != 0) {
        release_blocks(&updated);
        return -1;
    }

    // Si falla, no se sabe qué inodo quedó en el disco. Los bloques de ambos siguen
    // ocupados hasta el próximo arranque para que nadie los sobrescriba.
    if (store_inode(number, &updated) != 0) {
        return -1;
    }

    release_blocks(&previous);
    return 0;
}

int diskfs_read(uint32_t number, char *buffer) {
    const Inode *inode = &inodes[number];
    uint8_t block[DISKFS_BLOCK_SIZE];

    for (uint32_t i = 0; i < blocks_for(inode->size); i++) {
        uint32_t offset = i * DISKFS_BLOCK_SIZE;
        uint32_t bytes = inode->size - offset;

        if (bytes > DISKFS_BLOCK_SIZE) {
            bytes = DISKFS_BLOCK_SIZE;
        }
        if (ata_read(inode->blocks[i], 1, block) != 0) {
            return -1;
        }
        memcpy(buffer + offset, block, bytes);
    }

    return 0;
}
