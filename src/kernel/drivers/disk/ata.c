#include "ata.h"
#include "arch/interrupts.h"
#include "arch/io.h"
#include "drivers/pci/pci.h"
#include "drivers/timer/timer.h"
#include "lib/string.h"
#include "mm/kheap.h"
#include "mm/paging.h"

#include <stddef.h>

#define ATA_IRQ 14

// Puertos del canal primario
#define ATA_DATA         0x1F0
#define ATA_SECTOR_COUNT 0x1F2
#define ATA_LBA_LOW      0x1F3
#define ATA_LBA_MIDDLE   0x1F4
#define ATA_LBA_HIGH     0x1F5
#define ATA_DRIVE        0x1F6
#define ATA_COMMAND      0x1F7      // Al leerlo es el estado, y se confirma la interrupción
#define ATA_CONTROL      0x3F6      // Al leerlo es el estado, sin confirmar nada

#define DRIVE_SLAVE_LBA 0xF0        // Esclavo, con direccionamiento LBA

#define STATUS_ERROR 0x01
#define STATUS_DATA  0x08           // DRQ: listo para transferir datos
#define STATUS_FAULT 0x20
#define STATUS_READY 0x40
#define STATUS_BUSY  0x80
#define STATUS_NO_BUS 0xFF          // No hay nada conectado al canal

#define CONTROL_RESET 0x04

#define CMD_READ_PIO  0x20
#define CMD_WRITE_PIO 0x30
#define CMD_READ_DMA  0xC8
#define CMD_WRITE_DMA 0xCA
#define CMD_FLUSH     0xE7
#define CMD_IDENTIFY  0xEC

#define IDENTIFY_WORDS        256
#define IDENTIFY_CAPABILITIES 49
#define IDENTIFY_SECTORS_LOW  60
#define IDENTIFY_SECTORS_HIGH 61
#define CAPABILITY_DMA        0x0100

#define LBA28_SECTORS 0x10000000

// Registros de Bus Master del canal primario, relativos al BAR4 del controlador IDE
#define PCI_CLASS_STORAGE 0x01
#define PCI_SUBCLASS_IDE  0x01
#define BUS_MASTER_BAR    4
#define BM_COMMAND 0
#define BM_STATUS  2
#define BM_PRDT    4

#define BM_START          0x01
#define BM_TO_MEMORY      0x08      // El dispositivo escribe en la RAM: lectura de disco
#define BM_ERROR          0x02
#define BM_INTERRUPT      0x04

// Búfer intermedio: el que recibe el driver puede no estar alineado
#define DMA_PAGES   4
#define DMA_BYTES   (DMA_PAGES * PAGE_SIZE)
#define MAX_SECTORS (DMA_BYTES / ATA_SECTOR_SIZE)   // Por orden enviada al disco

#define PRD_LAST       0x8000
#define PRD_BOUNDARY   0x10000      // Ninguna zona puede cruzar un límite de 64 KiB

#define TIMEOUT_MS       5000
#define FLUSH_TIMEOUT_MS 30000      // El estándar permite hasta 30 segundos

// Physical Region Descriptor: una zona contigua de RAM física
typedef struct {
    uint32_t address;
    uint16_t bytes;
    uint16_t flags;
} __attribute__((packed)) Prd;

static uint32_t sector_count = 0;       // 0 = no hay disco
static uint16_t bus_master = 0;         // Puerto base; 0 = usar PIO
static Prd *prdt = NULL;
static uint8_t *dma_buffer = NULL;

static volatile int irq_received = 0;
static volatile uint8_t irq_status = 0;

static void ata_irq(const InterruptFrame *frame) {
    (void)frame;
    irq_status = inb(ATA_COMMAND);
    irq_received = 1;
}

// Tras elegir unidad o enviar una orden, el estado tarda 400 ns en ser válido
static void status_delay(void) {
    for (int i = 0; i < 4; i++) {
        inb(ATA_CONTROL);
    }
}

static int has_failed(uint8_t status) {
    return (status & (STATUS_ERROR | STATUS_FAULT)) != 0;
}

// Espera a que el disco no esté ocupado y tenga activos los bits indicados
static int wait_status(uint8_t bits, uint32_t timeout_ms) {
    uint32_t start = timer_ticks();

    for (;;) {
        uint8_t status = inb(ATA_COMMAND);

        if ((status & STATUS_BUSY) == 0) {
            if (has_failed(status)) {
                return -1;
            }
            if ((status & bits) == bits) {
                return 0;
            }
        }
        if (timer_expired(start, timeout_ms)) {
            return -1;
        }
    }
}

// Duerme la CPU hasta la IRQ14. El temporizador la despierta para comprobar el límite.
static int wait_irq(uint32_t timeout_ms) {
    uint32_t start = timer_ticks();
    int result = 0;

    // Igual que en el teclado: comprobar sin interrupciones para no perder el aviso
    interrupts_disable();
    while (!irq_received) {
        if (timer_expired(start, timeout_ms)) {
            result = -1;
            break;
        }
        interrupts_wait();
        interrupts_disable();
    }
    interrupts_enable();

    return result;
}

// Recupera el canal después de una orden sin terminar
static void reset_channel(void) {
    outb(ATA_CONTROL, CONTROL_RESET);
    status_delay();
    outb(ATA_CONTROL, 0);
    status_delay();

    uint32_t start = timer_ticks();
    while ((inb(ATA_CONTROL) & STATUS_BUSY) && !timer_expired(start, TIMEOUT_MS)) {
    }
}

// Elige el esclavo y espera a que acepte órdenes. Un error de la orden anterior sigue en
// el registro de estado, así que aquí no cuenta como fallo.
static int select_drive(uint32_t lba) {
    outb(ATA_DRIVE, (uint8_t)(DRIVE_SLAVE_LBA | ((lba >> 24) & 0x0F)));
    status_delay();

    uint32_t start = timer_ticks();
    while ((inb(ATA_COMMAND) & (STATUS_BUSY | STATUS_DATA | STATUS_READY)) != STATUS_READY) {
        if (timer_expired(start, TIMEOUT_MS)) {
            return -1;
        }
    }
    return 0;
}

static void send_command(uint8_t command, uint32_t lba, uint32_t count) {
    outb(ATA_SECTOR_COUNT, (uint8_t)count);
    outb(ATA_LBA_LOW, (uint8_t)(lba & 0xFF));
    outb(ATA_LBA_MIDDLE, (uint8_t)((lba >> 8) & 0xFF));
    outb(ATA_LBA_HIGH, (uint8_t)((lba >> 16) & 0xFF));

    irq_received = 0;
    outb(ATA_COMMAND, command);
}

static int crosses_boundary(uint32_t phys_addr, uint32_t bytes) {
    return phys_addr / PRD_BOUNDARY != (phys_addr + bytes - 1) / PRD_BOUNDARY;
}

// Describe el búfer, página a página: solo dentro de una página hay garantía de que las
// direcciones físicas son contiguas. El controlador DMA no usa la MMU y necesita estas.
static int build_prdt(const void *buffer, uint32_t bytes) {
    uint32_t virt_addr = (uint32_t)buffer;
    uint32_t entry = 0;

    while (bytes > 0) {
        uint32_t chunk = PAGE_SIZE - virt_addr % PAGE_SIZE;
        if (chunk > bytes) {
            chunk = bytes;
        }

        uint32_t phys_addr = paging_virt_to_phys(virt_addr);
        if (entry == DMA_PAGES || phys_addr == 0 || crosses_boundary(phys_addr, chunk)) {
            return -1;
        }

        prdt[entry].address = phys_addr;
        prdt[entry].bytes = (uint16_t)chunk;
        prdt[entry].flags = 0;
        entry++;

        virt_addr += chunk;
        bytes -= chunk;
    }

    if (entry == 0) {
        return -1;
    }
    prdt[entry - 1].flags = PRD_LAST;
    return 0;
}

// Transfiere entre el disco y dma_buffer. Mientras tanto, la CPU duerme.
static int transfer_dma(uint32_t lba, uint32_t count, int write) {
    uint8_t direction = write ? 0 : BM_TO_MEMORY;

    if (build_prdt(dma_buffer, count * ATA_SECTOR_SIZE) != 0 || select_drive(lba) != 0) {
        return -1;
    }

    outb(bus_master + BM_COMMAND, direction);
    outl(bus_master + BM_PRDT, paging_virt_to_phys((uint32_t)prdt));
    // Estos dos bits se borran escribiendo un 1
    outb(bus_master + BM_STATUS, inb(bus_master + BM_STATUS) | BM_ERROR | BM_INTERRUPT);

    send_command(write ? CMD_WRITE_DMA : CMD_READ_DMA, lba, count);
    outb(bus_master + BM_COMMAND, direction | BM_START);

    int result = wait_irq(TIMEOUT_MS);

    uint8_t bm_status = inb(bus_master + BM_STATUS);
    outb(bus_master + BM_COMMAND, direction);
    outb(bus_master + BM_STATUS, bm_status | BM_ERROR | BM_INTERRUPT);

    if (result != 0) {
        reset_channel();
        return -1;
    }
    return has_failed(irq_status) || (bm_status & BM_ERROR) ? -1 : 0;
}

// Transfiere con la CPU, sector a sector
static int transfer_pio(uint32_t lba, uint32_t count, void *read_to, const void *write_from) {
    if (select_drive(lba) != 0) {
        return -1;
    }

    send_command(write_from != NULL ? CMD_WRITE_PIO : CMD_READ_PIO, lba, count);
    status_delay();

    for (uint32_t i = 0; i < count; i++) {
        uint32_t offset = i * ATA_SECTOR_SIZE;

        if (wait_status(STATUS_DATA, TIMEOUT_MS) != 0) {
            reset_channel();
            return -1;
        }
        if (write_from != NULL) {
            outsw(ATA_DATA, (const uint8_t *)write_from + offset, ATA_SECTOR_SIZE / 2);
        } else {
            insw(ATA_DATA, (uint8_t *)read_to + offset, ATA_SECTOR_SIZE / 2);
        }
        status_delay();
    }

    return wait_status(STATUS_READY, TIMEOUT_MS);
}

static int is_valid_range(uint32_t lba, uint32_t count) {
    return count > 0 && lba < sector_count && count <= sector_count - lba;
}

// Lee la identificación del disco. Devuelve -1 si no hay un disco ATA.
static int identify(uint16_t *data) {
    if (inb(ATA_CONTROL) == STATUS_NO_BUS) {
        return -1;
    }

    outb(ATA_DRIVE, DRIVE_SLAVE_LBA);
    status_delay();
    send_command(CMD_IDENTIFY, 0, 0);
    status_delay();

    // Sin esclavo, el estado es 0. Un CD-ROM rechaza la orden con un error.
    if (inb(ATA_COMMAND) == 0 || wait_status(STATUS_DATA, TIMEOUT_MS) != 0) {
        return -1;
    }

    insw(ATA_DATA, data, IDENTIFY_WORDS);
    return 0;
}

// Si falta algo para usar DMA, bus_master queda a 0 y el driver trabaja con PIO
static void init_dma(void) {
    PciAddress controller;

    if (pci_find_class(PCI_CLASS_STORAGE, PCI_SUBCLASS_IDE, &controller) != 0) {
        return;
    }

    uint16_t base = pci_read_io_bar(controller, BUS_MASTER_BAR);
    if (base == 0) {
        return;
    }

    // Alinear la tabla a una potencia de 2 no menor que ella impide que cambie de página
    prdt = kmalloc_aligned(DMA_PAGES * sizeof(Prd), 64);
    dma_buffer = kmalloc_aligned(DMA_BYTES, PAGE_SIZE);

    uint32_t table = prdt != NULL ? paging_virt_to_phys((uint32_t)prdt) : 0;
    if (dma_buffer == NULL || table == 0 ||
        crosses_boundary(table, DMA_PAGES * sizeof(Prd))) {
        kfree(prdt);
        kfree(dma_buffer);
        return;
    }

    pci_enable_bus_master(controller);
    bus_master = base;
}

int ata_init(void) {
    uint16_t data[IDENTIFY_WORDS];

    interrupts_register(IRQ_BASE + ATA_IRQ, ata_irq);
    outb(ATA_CONTROL, 0);       // Permitir que el disco genere interrupciones
    irq_unmask(ATA_IRQ);

    if (identify(data) != 0) {
        return -1;
    }

    sector_count = data[IDENTIFY_SECTORS_LOW] | ((uint32_t)data[IDENTIFY_SECTORS_HIGH] << 16);
    if (sector_count > LBA28_SECTORS) {
        sector_count = LBA28_SECTORS;
    }
    if (sector_count == 0) {
        return -1;
    }

    if (data[IDENTIFY_CAPABILITIES] & CAPABILITY_DMA) {
        init_dma();
    }
    return 0;
}

uint32_t ata_sector_count(void) {
    return sector_count;
}

int ata_uses_dma(void) {
    return bus_master != 0;
}

int ata_read(uint32_t lba, uint32_t count, void *buffer) {
    uint8_t *to = buffer;

    if (!is_valid_range(lba, count)) {
        return -1;
    }

    while (count > 0) {
        uint32_t sectors = count < MAX_SECTORS ? count : MAX_SECTORS;

        if (ata_uses_dma()) {
            if (transfer_dma(lba, sectors, 0) != 0) {
                return -1;
            }
            memcpy(to, dma_buffer, sectors * ATA_SECTOR_SIZE);
        } else if (transfer_pio(lba, sectors, to, NULL) != 0) {
            return -1;
        }

        lba += sectors;
        count -= sectors;
        to += sectors * ATA_SECTOR_SIZE;
    }

    return 0;
}

int ata_write(uint32_t lba, uint32_t count, const void *buffer) {
    const uint8_t *from = buffer;

    if (!is_valid_range(lba, count)) {
        return -1;
    }

    while (count > 0) {
        uint32_t sectors = count < MAX_SECTORS ? count : MAX_SECTORS;

        if (ata_uses_dma()) {
            memcpy(dma_buffer, from, sectors * ATA_SECTOR_SIZE);
            if (transfer_dma(lba, sectors, 1) != 0) {
                return -1;
            }
        } else if (transfer_pio(lba, sectors, NULL, from) != 0) {
            return -1;
        }

        lba += sectors;
        count -= sectors;
        from += sectors * ATA_SECTOR_SIZE;
    }

    return 0;
}

int ata_flush(void) {
    if (sector_count == 0 || select_drive(0) != 0) {
        return -1;
    }

    send_command(CMD_FLUSH, 0, 0);
    if (wait_irq(FLUSH_TIMEOUT_MS) != 0) {
        reset_channel();
        return -1;
    }
    return has_failed(irq_status) ? -1 : 0;
}
