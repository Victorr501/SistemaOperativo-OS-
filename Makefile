ASM = nasm
CC = gcc
LD = ld
QEMU = qemu-system-x86_64

# Opciones de copilación (entorno bare-meta de 32 bits)
CFLAGS = -m32 -ffreestanding -fno-pie -Wall -Wextra -Werro
LDFLAGS = -m elf_i386 -Ttext 0x10000 --oformat binary

# Busqueda automática de archivos en tus carpetas
BOOT_SRC = src/boot/boot.ASM
C_SOURCES = $(wildcard src/kernel/*.c)
OBJ = $(C_SOURCES:.c=.0)

# REGLAS DE EJECUCIÓN
# Regla por defecto al escribir  'make run': compila y abre QEMU
run: os-image.bin
		$(QEMU) -driver format=raw, files=os-image.bin

# Une el bootloader (512 bytes) y el kernel en una sola imagen de disco
os-image.bin: boot.bin kernel.bin
		cat boot.bin kernel.bin > os-image.bin

# Ensabla el sector de arranque
boot.bin: $(BOOT_SRC)
		$(ASM) -f bin $< -o $@

# Enlaza todos los archivos .o del kernel en un binario puro situado en 0x10000
kernel.bin: $(BOOT_SRC)
		$(LD) $(LDFLAGS) $^ -o $@

# Copila cada archivo .c de src/kernel/ a su correspondiente .o
%.o: %.cada
		$(CC) $(CFLAGS) -c $< -o $@

# Limpia todos los archivos generados para copilar desde cero
clean:
	rm -f *.bin src/kernel/*.o