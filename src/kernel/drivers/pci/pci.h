// Bus PCI: localiza dispositivos y accede a su configuración

#ifndef PCI_H
#define PCI_H

#include <stdint.h>

typedef struct {
    uint8_t bus;
    uint8_t device;
    uint8_t function;
} PciAddress;

// offset es la posición del registro dentro de la configuración, en bytes
uint32_t pci_read_config_dword(PciAddress address, uint8_t offset);
void pci_write_config_word(PciAddress address, uint8_t offset, uint16_t value);

// Busca el primer dispositivo de una clase. Devuelve 0 si lo encuentra y -1 si no.
int pci_find_class(uint8_t class_code, uint8_t subclass, PciAddress *result);

// Puerto base de un BAR (0-5), o 0 si no existe o no usa puertos de E/S
uint16_t pci_read_io_bar(PciAddress address, uint8_t bar);

// Permite que el dispositivo responda a sus puertos y acceda por sí mismo a la RAM (DMA)
void pci_enable_bus_master(PciAddress address);

#endif
