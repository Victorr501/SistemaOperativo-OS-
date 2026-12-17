ASM = nasm
CC = gcc
LD = ld
QEMU = qemu-system-x86_64

CFLAGS = -m32 -ffreestanding -fno-pie -Wall -Wextra -Werror
LDFLAGS = -m elf_i386 -T linker.ld --oformat binary

BOOT_SRC = src/boot/boot.asm
ENTRY_SRC = src/boot/kernel_entry.asm
ENTRY_OBJ = src/boot/kernel_entry.o

C_SOURCES = $(wildcard src/kernel/*.c) $(wildcard src/kernel/*/*.c)
OBJ = $(C_SOURCES:.c=.o)

run: os-image.bin
	$(QEMU) -drive format=raw,file=os-image.bin

os-image.bin: boot.bin kernel.bin
	cat boot.bin kernel.bin > os-image.bin

boot.bin: $(BOOT_SRC)
	$(ASM) -f bin $< -o $@

kernel.bin: $(ENTRY_OBJ) $(OBJ)
	$(LD) $(LDFLAGS) $^ -o $@

$(ENTRY_OBJ): $(ENTRY_SRC)
	$(ASM) -f elf32 $< -o $@

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f *.bin src/boot/*.o src/kernel/*.o src/kernel/*/*.o