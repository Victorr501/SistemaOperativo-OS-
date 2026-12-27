#include "pci.h"
#include "arch/io.h"

#define CONFIG_ADDRESS 0xCF8
#define CONFIG_DATA    0xCFC
#define CONFIG_ENABLE  0x80000000

#define DEVICES_PER_BUS      32
#define FUNCTIONS_PER_DEVICE 8

#define REG_VENDOR      0x00
#define REG_COMMAND     0x04
#define REG_CLASS       0x08
#define REG_HEADER_TYPE 0x0C
#define REG_BAR0        0x10

#define NO_DEVICE          0xFFFF
#define MULTIFUNCTION      0x00800000   // Bit 7 del tipo de cabecera, en el tercer byte
#define COMMAND_IO         0x0001
#define COMMAND_BUS_MASTER 0x0004
#define BAR_IS_IO          0x1

static void select_register(PciAddress address, uint8_t offset) {
    outl(CONFIG_ADDRESS, CONFIG_ENABLE | ((uint32_t)address.bus << 16) |
                         ((uint32_t)address.device << 11) |
                         ((uint32_t)address.function << 8) | (offset & 0xFC));
}

uint32_t pci_read_config_dword(PciAddress address, uint8_t offset) {
    select_register(address, offset);
    return inl(CONFIG_DATA);
}

void pci_write_config_word(PciAddress address, uint8_t offset, uint16_t value) {
    // Escribir solo 16 bits: junto al registro de comandos está el de estado, cuyos bits
    // se borran al escribir en ellos
    select_register(address, offset);
    outw((uint16_t)(CONFIG_DATA + (offset & 2)), value);
}

int pci_find_class(uint8_t class_code, uint8_t subclass, PciAddress *result) {
    for (uint32_t bus = 0; bus < 256; bus++) {
        for (uint32_t device = 0; device < DEVICES_PER_BUS; device++) {
            PciAddress address = {(uint8_t)bus, (uint8_t)device, 0};

            if ((pci_read_config_dword(address, REG_VENDOR) & 0xFFFF) == NO_DEVICE) {
                continue;
            }

            uint32_t header = pci_read_config_dword(address, REG_HEADER_TYPE);
            uint32_t functions = header & MULTIFUNCTION ? FUNCTIONS_PER_DEVICE : 1;

            for (uint32_t function = 0; function < functions; function++) {
                address.function = (uint8_t)function;
                if ((pci_read_config_dword(address, REG_VENDOR) & 0xFFFF) == NO_DEVICE) {
                    continue;
                }

                uint32_t class_register = pci_read_config_dword(address, REG_CLASS);
                if (class_register >> 24 == class_code &&
                    ((class_register >> 16) & 0xFF) == subclass) {
                    *result = address;
                    return 0;
                }
            }
        }
    }

    return -1;
}

uint16_t pci_read_io_bar(PciAddress address, uint8_t bar) {
    if (bar > 5) {
        return 0;
    }

    uint32_t value = pci_read_config_dword(address, (uint8_t)(REG_BAR0 + bar * 4));
    return value & BAR_IS_IO ? (uint16_t)(value & 0xFFFC) : 0;
}

void pci_enable_bus_master(PciAddress address) {
    uint16_t command = (uint16_t)pci_read_config_dword(address, REG_COMMAND);

    pci_write_config_word(address, REG_COMMAND, command | COMMAND_IO | COMMAND_BUS_MASTER);
}
