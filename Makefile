ASM = nasm
CC = gcc
LD = ld
QEMU = qemu-system-x86_64

# Flags de compilación bare-metal 32 bits (-I permite rutas limpias en #include)
# -MMD -MP anotan en archivos .d de qué cabeceras depende cada objeto
CFLAGS = -m32 -ffreestanding -fno-pie -Wall -Wextra -Werror -Isrc/kernel -Isrc -MMD -MP
LDFLAGS = -m elf_i386 -T linker.ld --oformat binary

# Disco de datos, separado de la imagen de arranque
DISK_IMG = disk.img
DISK_SIZE = 16M

# Bootloader y punto de entrada
BOOT_SRC = src/boot/boot.asm
ENTRY_SRC = src/boot/kernel_entry.asm
ENTRY_OBJ = src/boot/kernel_entry.o

# Búsqueda recursiva en todas las capas de src/kernel y src/user
C_SOURCES = $(shell find src/kernel src/user -name '*.c' 2>/dev/null)
ASM_SOURCES = $(shell find src/kernel -name '*.asm' 2>/dev/null)

OBJ = $(C_SOURCES:.c=.o) $(ASM_SOURCES:.asm=.o)

# Ejecutar en QEMU
# index=0 es el disco de arranque e index=1, el de los archivos: el kernel solo escribe en el segundo
run: os-image.bin $(DISK_IMG)
	$(QEMU) -drive file=os-image.bin,format=raw,index=0,media=disk \
	        -drive file=$(DISK_IMG),format=raw,index=1,media=disk

# Disco persistente de los archivos. Solo se crea si no existe, y clean no lo borra
$(DISK_IMG):
	truncate -s $(DISK_SIZE) $@

# Imagen final combinada, rellena con ceros hasta completar el último sector
os-image.bin: boot.bin kernel.bin
	cat boot.bin kernel.bin > os-image.bin
	truncate -s %512 os-image.bin

# Ensamblar bootloader (512 bytes) indicándole cuántos sectores ocupa el kernel
boot.bin: $(BOOT_SRC) kernel.bin
	$(ASM) -f bin -DKERNEL_SECTORS=$$(( ($$(stat -c %s kernel.bin) + 511) / 512 )) $< -o $@

# Enlazar kernel completo (kernel_entry.o SIEMPRE primero)
kernel.bin: $(ENTRY_OBJ) $(OBJ) linker.ld
	$(LD) $(LDFLAGS) $(filter %.o,$^) -o $@

# Ensamblar archivos ASM del núcleo (kernel_entry, IDT/ISR en arch/, etc.)
%.o: %.asm
	$(ASM) -f elf32 $< -o $@

# Compilar cualquier archivo C en cualquier subcarpeta
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# Recompilar los .c cuando cambie una cabecera que incluyan
-include $(C_SOURCES:.c=.d)

# Limpiar todos los binarios y objetos de todas las carpetas
clean:
	find src -name '*.[od]' -delete
	rm -f *.bin