ASM = nasm
CC = gcc
LD = ld
QEMU = qemu-system-x86_64

# Flags de compilación bare-metal 32 bits (-Isrc/kernel permite rutas limpias en #include)
CFLAGS = -m32 -ffreestanding -fno-pie -Wall -Wextra -Werror -Isrc/kernel
LDFLAGS = -m elf_i386 -T linker.ld --oformat binary

# Bootloader y punto de entrada
BOOT_SRC = src/boot/boot.asm
ENTRY_SRC = src/boot/kernel_entry.asm
ENTRY_OBJ = src/boot/kernel_entry.o

# Búsqueda recursiva en todas las capas de src/kernel y src/user
C_SOURCES = $(shell find src/kernel src/user -name '*.c' 2>/dev/null)
ASM_SOURCES = $(shell find src/kernel -name '*.asm' 2>/dev/null)

OBJ = $(C_SOURCES:.c=.o) $(ASM_SOURCES:.asm=.o)

# Ejecutar en QEMU
run: os-image.bin
	$(QEMU) -drive format=raw,file=os-image.bin

# Imagen final combinada
os-image.bin: boot.bin kernel.bin
	cat boot.bin kernel.bin > os-image.bin

# Ensamblar bootloader (512 bytes)
boot.bin: $(BOOT_SRC)
	$(ASM) -f bin $< -o $@

# Enlazar kernel completo (kernel_entry.o SIEMPRE primero)
kernel.bin: $(ENTRY_OBJ) $(OBJ)
	$(LD) $(LDFLAGS) $^ -o $@

# Ensamblar archivos ASM del núcleo (kernel_entry, IDT/ISR en arch/, etc.)
%.o: %.asm
	$(ASM) -f elf32 $< -o $@

# Compilar cualquier archivo C en cualquier subcarpeta
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# Limpiar todos los binarios y objetos de todas las carpetas
clean:
	find src -name '*.o' -delete
	rm -f *.bin