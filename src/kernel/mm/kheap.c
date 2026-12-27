#include "kheap.h"
#include "paging.h"

#include <stddef.h>

#define HEAP_START     0xD0000000
#define HEAP_MAX_SIZE  (16u * 1024 * 1024)
#define MIN_ALIGNMENT  16

#define MAGIC_USED 0x05ED05ED
#define MAGIC_FREE 0xF4EEF4EE

// Precede a cada bloque. Los bloques son contiguos: el siguiente empieza donde acaba este.
typedef struct Block {
    uint32_t size;          // Bytes utilizables, sin contar la cabecera
    uint32_t magic;         // MAGIC_USED o MAGIC_FREE
    struct Block *prev;
    struct Block *next;
} Block;

_Static_assert(sizeof(Block) == MIN_ALIGNMENT, "La cabecera rompería la alineación");

// Un resto menor no se separa: no cabrían su cabecera y un contenido mínimo
#define MIN_SPLIT (sizeof(Block) + MIN_ALIGNMENT)

static Block *first_block = NULL;
static Block *last_block = NULL;
static uint32_t heap_end = HEAP_START;

static uint32_t align_up(uint32_t value, uint32_t alignment) {
    return (value + alignment - 1) & ~(alignment - 1);
}

static uint32_t payload_of(const Block *block) {
    return (uint32_t)block + sizeof(Block);
}

// Divide un bloque: conserva size bytes y convierte el resto en otro bloque libre
static Block *split(Block *block, uint32_t size) {
    Block *rest = (Block *)(payload_of(block) + size);

    rest->size = block->size - size - sizeof(Block);
    rest->magic = MAGIC_FREE;
    rest->prev = block;
    rest->next = block->next;

    if (rest->next != NULL) {
        rest->next->prev = rest;
    } else {
        last_block = rest;
    }

    block->size = size;
    block->next = rest;
    return rest;
}

// Une a block el bloque siguiente
static void merge_next(Block *block) {
    Block *next = block->next;

    block->size += sizeof(Block) + next->size;
    block->next = next->next;
    if (block->next != NULL) {
        block->next->prev = block;
    } else {
        last_block = block;
    }

    next->magic = 0;        // Un kfree repetido no debe reconocer la cabecera antigua
}

static void release(Block *block) {
    block->magic = MAGIC_FREE;

    if (block->next != NULL && block->next->magic == MAGIC_FREE) {
        merge_next(block);
    }
    if (block->prev != NULL && block->prev->magic == MAGIC_FREE) {
        merge_next(block->prev);
    }
}

// Añade al final del heap páginas suficientes para size bytes
static int grow(uint32_t size) {
    uint32_t start = heap_end;
    uint32_t bytes = align_up(size, PAGE_SIZE);

    if (bytes > HEAP_START + HEAP_MAX_SIZE - heap_end) {
        return -1;
    }

    for (uint32_t offset = 0; offset < bytes; offset += PAGE_SIZE) {
        if (paging_alloc_page(start + offset, PAGE_WRITABLE) != 0) {
            while (offset > 0) {
                offset -= PAGE_SIZE;
                paging_free_page(start + offset);
            }
            return -1;
        }
    }
    heap_end += bytes;

    Block *block = (Block *)start;
    block->size = bytes - sizeof(Block);
    block->prev = last_block;
    block->next = NULL;

    if (last_block != NULL) {
        last_block->next = block;
    } else {
        first_block = block;
    }
    last_block = block;

    release(block);         // Se une al anterior si estaba libre
    return 0;
}

static void *allocate(uint32_t size, uint32_t alignment) {
    for (Block *block = first_block; block != NULL; block = block->next) {
        if (block->magic != MAGIC_FREE || block->size < size) {
            continue;
        }

        uint32_t payload = payload_of(block);
        uint32_t aligned = align_up(payload, alignment);

        // El hueco que deja la alineación debe poder ser un bloque libre
        while (aligned != payload && aligned - payload < MIN_SPLIT) {
            aligned += alignment;
        }

        uint32_t gap = aligned - payload;
        if (gap > block->size || block->size - gap < size) {
            continue;
        }

        if (gap > 0) {
            block = split(block, gap - sizeof(Block));
        }
        if (block->size - size >= MIN_SPLIT) {
            split(block, size);
        }

        block->magic = MAGIC_USED;
        return (void *)payload_of(block);
    }

    return NULL;
}

int kheap_init(void) {
    return grow(PAGE_SIZE);
}

void *kmalloc_aligned(uint32_t size, uint32_t alignment) {
    if (size == 0 || size > HEAP_MAX_SIZE || alignment == 0 || alignment > HEAP_MAX_SIZE ||
        (alignment & (alignment - 1)) != 0) {
        return NULL;
    }

    if (alignment < MIN_ALIGNMENT) {
        alignment = MIN_ALIGNMENT;
    }
    size = align_up(size, MIN_ALIGNMENT);

    void *pointer = allocate(size, alignment);
    if (pointer != NULL) {
        return pointer;
    }

    // Peor caso: cabecera nueva más el hueco máximo de la alineación
    if (grow(size + alignment + sizeof(Block) + MIN_SPLIT) != 0) {
        return NULL;
    }
    return allocate(size, alignment);
}

void *kmalloc(uint32_t size) {
    return kmalloc_aligned(size, MIN_ALIGNMENT);
}

void kfree(void *pointer) {
    uint32_t address = (uint32_t)pointer;

    if (address < HEAP_START + sizeof(Block) || address >= heap_end ||
        address % MIN_ALIGNMENT != 0) {
        return;
    }

    Block *block = (Block *)(address - sizeof(Block));
    if (block->magic == MAGIC_USED) {
        release(block);
    }
}
