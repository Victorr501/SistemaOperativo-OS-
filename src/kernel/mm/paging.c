#include "paging.h"
#include "pmm.h"
#include "arch/tss.h"
#include "lib/string.h"

#define ENTRY_COUNT   1024
#define ENTRY_PRESENT 0x1
#define ADDRESS_MASK  0xFFFFF000
#define CR0_PAGING    0x80000000

// La última entrada del directorio apunta al propio directorio. Así, las tablas aparecen
// siempre en estas direcciones, estén donde estén en la RAM.
#define RECURSIVE_ENTRY (ENTRY_COUNT - 1)
#define TABLES_ADDRESS  0xFFC00000
#define DIRECTORY       ((volatile uint32_t *)0xFFFFF000)

// La pila del kernel va de 0x90000 a 0x81000. Bajar de ahí provoca un fallo de página en
// lugar de sobrescribir el kernel.
#define KERNEL_STACK_GUARD 0x80000

// Pilas de las tareas: cada hueco empieza por una página que nunca se mapea
#define STACKS_ADDRESS   0xE0000000
#define STACK_PAGES      2
#define STACK_SLOT_SIZE  ((STACK_PAGES + 1) * PAGE_SIZE)
#define STACK_SLOT_COUNT 16

static uint32_t directory_index(uint32_t virt_addr) {
    return virt_addr >> 22;
}

static volatile uint32_t *table_of(uint32_t virt_addr) {
    return (volatile uint32_t *)(TABLES_ADDRESS + directory_index(virt_addr) * PAGE_SIZE);
}

static volatile uint32_t *entry_of(uint32_t virt_addr) {
    return &table_of(virt_addr)[(virt_addr >> 12) % ENTRY_COUNT];
}

// La CPU guarda traducciones en la TLB: hay que descartar la de la página que cambia
static void invalidate(uint32_t virt_addr) {
    __asm__ volatile("invlpg (%0)" : : "r"(virt_addr) : "memory");
}

int paging_init(void) {
    uint32_t directory_frame = pmm_alloc_frame();
    uint32_t table_frame = pmm_alloc_frame();

    if (directory_frame == 0 || table_frame == 0) {
        return -1;
    }

    // Sin paginación todavía, las direcciones físicas se usan directamente
    uint32_t *directory = (uint32_t *)directory_frame;
    uint32_t *table = (uint32_t *)table_frame;

    memset(directory, 0, PAGE_SIZE);
    for (uint32_t i = 0; i < ENTRY_COUNT; i++) {
        table[i] = i * PAGE_SIZE | PAGE_WRITABLE | ENTRY_PRESENT;
    }
    table[KERNEL_STACK_GUARD / PAGE_SIZE] = 0;

    directory[0] = table_frame | PAGE_WRITABLE | ENTRY_PRESENT;
    directory[RECURSIVE_ENTRY] = directory_frame | PAGE_WRITABLE | ENTRY_PRESENT;

    tss_set_double_fault_cr3(directory_frame);

    uint32_t cr0;
    paging_switch_directory(directory_frame);
    __asm__ volatile("mov %%cr0, %0" : "=r"(cr0));
    __asm__ volatile("mov %0, %%cr0" : : "r"(cr0 | CR0_PAGING) : "memory");
    return 0;
}

int paging_map(uint32_t virt_addr, uint32_t phys_addr, uint32_t flags) {
    uint32_t index = directory_index(virt_addr);

    if (index == RECURSIVE_ENTRY || virt_addr % PAGE_SIZE != 0 || phys_addr % PAGE_SIZE != 0) {
        return -1;
    }

    flags &= PAGE_WRITABLE | PAGE_USER;

    if ((DIRECTORY[index] & ENTRY_PRESENT) == 0) {
        uint32_t frame = pmm_alloc_frame();
        if (frame == 0) {
            return -1;
        }

        DIRECTORY[index] = frame | PAGE_WRITABLE | ENTRY_PRESENT;
        invalidate((uint32_t)table_of(virt_addr));
        memset((void *)table_of(virt_addr), 0, PAGE_SIZE);
    }

    volatile uint32_t *entry = entry_of(virt_addr);
    if (*entry & ENTRY_PRESENT) {
        return -1;
    }

    // El anillo 3 necesita permiso en el directorio y también en la tabla
    DIRECTORY[index] |= flags & PAGE_USER;
    *entry = phys_addr | flags | ENTRY_PRESENT;
    invalidate(virt_addr);
    return 0;
}

void paging_unmap(uint32_t virt_addr) {
    if (directory_index(virt_addr) == RECURSIVE_ENTRY || paging_virt_to_phys(virt_addr) == 0) {
        return;
    }

    *entry_of(virt_addr) = 0;
    invalidate(virt_addr);
}

int paging_alloc_page(uint32_t virt_addr, uint32_t flags) {
    uint32_t frame = pmm_alloc_frame();

    if (frame == 0) {
        return -1;
    }

    if (paging_map(virt_addr, frame, flags) != 0) {
        pmm_free_frame(frame);
        return -1;
    }

    return 0;
}

void paging_free_page(uint32_t virt_addr) {
    uint32_t phys_addr = paging_virt_to_phys(virt_addr);

    if (phys_addr != 0) {
        paging_unmap(virt_addr);
        pmm_free_frame(phys_addr);
    }
}

uint32_t paging_alloc_stack(void) {
    for (uint32_t slot = 0; slot < STACK_SLOT_COUNT; slot++) {
        uint32_t bottom = STACKS_ADDRESS + slot * STACK_SLOT_SIZE + PAGE_SIZE;

        if (paging_virt_to_phys(bottom) != 0) {
            continue;
        }

        for (uint32_t page = 0; page < STACK_PAGES; page++) {
            if (paging_alloc_page(bottom + page * PAGE_SIZE, PAGE_WRITABLE) != 0) {
                while (page > 0) {
                    page--;
                    paging_free_page(bottom + page * PAGE_SIZE);
                }
                return 0;
            }
        }

        return bottom + STACK_PAGES * PAGE_SIZE;
    }

    return 0;
}

uint32_t paging_virt_to_phys(uint32_t virt_addr) {
    // La tabla solo se puede consultar si el directorio dice que existe
    if ((DIRECTORY[directory_index(virt_addr)] & ENTRY_PRESENT) == 0) {
        return 0;
    }

    uint32_t entry = *entry_of(virt_addr);
    if ((entry & ENTRY_PRESENT) == 0) {
        return 0;
    }

    return (entry & ADDRESS_MASK) | (virt_addr % PAGE_SIZE);
}

uint32_t paging_current_directory(void) {
    uint32_t cr3;

    __asm__ volatile("mov %%cr3, %0" : "=r"(cr3));
    return cr3;
}

void paging_switch_directory(uint32_t directory) {
    __asm__ volatile("mov %0, %%cr3" : : "r"(directory) : "memory");
}

uint32_t paging_fault_address(void) {
    uint32_t cr2;

    __asm__ volatile("mov %%cr2, %0" : "=r"(cr2));
    return cr2;
}
