#include "pmm.h"
#include "lib/string.h"

#define MEMORY_MAP_ADDRESS 0x500    // Igual que MEMORY_MAP en boot.asm
#define MEMORY_MAP_MAX     32
#define MEMORY_USABLE      1        // Tipo E820 de la RAM libre

#define MAX_MEMORY  (256u * 1024 * 1024)            // La RAM que exceda no se usa
#define FRAME_COUNT (MAX_MEMORY / PMM_FRAME_SIZE)

// Debajo de 1 MiB están la BIOS, el bootloader, el kernel, su pila y la memoria de video
#define FIRST_FRAME (0x100000 / PMM_FRAME_SIZE)

typedef struct {
    uint64_t base;
    uint64_t length;
    uint32_t type;
} __attribute__((packed)) MemoryRegion;

typedef struct {
    uint32_t count;
    MemoryRegion regions[MEMORY_MAP_MAX];
} __attribute__((packed)) MemoryMap;

static uint8_t bitmap[FRAME_COUNT / 8];     // Un bit por marco: 1 = ocupado
static uint32_t free_frames = 0;
static uint32_t next_frame = FIRST_FRAME;   // Ningún marco anterior está libre

static int is_used(uint32_t frame) {
    return (bitmap[frame / 8] >> (frame % 8)) & 1;
}

static void set_used(uint32_t frame) {
    if (!is_used(frame)) {
        bitmap[frame / 8] |= (uint8_t)(1 << (frame % 8));
        free_frames--;
    }
}

static void set_free(uint32_t frame) {
    if (is_used(frame)) {
        bitmap[frame / 8] &= (uint8_t)~(1 << (frame % 8));
        free_frames++;
    }
}

// Marca una zona. De la RAM libre solo cuentan los marcos completos; de la reservada,
// también los que toca en parte.
static void mark_region(const MemoryRegion *region, int usable) {
    uint64_t start = region->base;
    uint64_t end = region->base + region->length;

    if (start >= MAX_MEMORY) {
        return;
    }
    if (end > MAX_MEMORY || end < start) {
        end = MAX_MEMORY;
    }

    uint32_t round_up = PMM_FRAME_SIZE - 1;
    uint32_t first = ((uint32_t)start + (usable ? round_up : 0)) / PMM_FRAME_SIZE;
    uint32_t last = ((uint32_t)end + (usable ? 0 : round_up)) / PMM_FRAME_SIZE;

    if (first < FIRST_FRAME) {
        first = FIRST_FRAME;
    }

    for (uint32_t frame = first; frame < last; frame++) {
        if (usable) {
            set_free(frame);
        } else {
            set_used(frame);
        }
    }
}

int pmm_init(void) {
    const MemoryMap *map = (const MemoryMap *)MEMORY_MAP_ADDRESS;
    uint32_t count = map->count < MEMORY_MAP_MAX ? map->count : MEMORY_MAP_MAX;

    memset(bitmap, 0xFF, sizeof(bitmap));

    for (uint32_t i = 0; i < count; i++) {
        if (map->regions[i].type == MEMORY_USABLE) {
            mark_region(&map->regions[i], 1);
        }
    }

    // Después de las libres: si dos zonas se solapan, manda la reservada
    for (uint32_t i = 0; i < count; i++) {
        if (map->regions[i].type != MEMORY_USABLE && map->regions[i].length > 0) {
            mark_region(&map->regions[i], 0);
        }
    }

    return free_frames > 0 ? 0 : -1;
}

uint32_t pmm_alloc_frame(void) {
    for (uint32_t frame = next_frame; frame < FRAME_COUNT; frame++) {
        if (!is_used(frame)) {
            set_used(frame);
            next_frame = frame + 1;
            return frame * PMM_FRAME_SIZE;
        }
    }

    next_frame = FRAME_COUNT;
    return 0;
}

void pmm_free_frame(uint32_t address) {
    uint32_t frame = address / PMM_FRAME_SIZE;

    if (frame < FIRST_FRAME || frame >= FRAME_COUNT) {
        return;
    }

    set_free(frame);
    if (frame < next_frame) {
        next_frame = frame;
    }
}

uint32_t pmm_free_count(void) {
    return free_frames;
}
