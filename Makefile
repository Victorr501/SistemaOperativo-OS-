ASM = nasm
CC = gcc
LD = ld
QEMU = qemu-system-x86_64

# Opciones de compilación (entorno bare-metal de 32 bits)
CFLAGS = -m32 -ffreestanding -fno-pie -Wall -Wextra -Werror
LDFLAGS = -m elf_i386 -Ttext 0x10000 --oformat binary

# Búsqueda de archivos
BOOT_SRC = src/boot/boot.asm
C_SOURCES = $(wildcard src/kernel/*.c)
OBJ = $(C_SOURCES:.c=.o)

# REGLAS DE EJECUCIÓN
# Por ahora arranca directamente boot.bin mientras no haya kernel en C
run: boot.bin
	$(QEMU) -drive format=raw,file=boot.bin

# Ensambla el sector de arranque (512 bytes)
boot.bin: $(BOOT_SRC)
	$(ASM) -f bin $< -o $@

# --- DESCOMENTAR ESTAS REGLAS CUANDO CREES src/kernel/kernel.c ---
# os-image.bin: boot.bin kernel.bin
# 	cat boot.bin kernel.bin > os-image.bin
#
# kernel.bin: $(OBJ)
# 	$(LD) $(LDFLAGS) $^ -o $@
#
# %.o: %.c
# 	$(CC) $(CFLAGS) -c $< -o $@
# ------------------------------------------------------------------

# Limpia todos los archivos generados para compilar desde cero
clean:
	rm -f *.bin src/kernel/*.o