[BITS 32]
[global gdt_flush]

KERNEL_CODE equ 0x08                ; Iguales que en gdt.h
KERNEL_DATA equ 0x10

section .text

; void gdt_flush(const GdtPointer *pointer)
gdt_flush:
    mov eax, [esp + 4]
    lgdt [eax]

    ; La CPU conserva los descriptores antiguos hasta que se recarga cada registro
    mov ax, KERNEL_DATA
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax
    jmp KERNEL_CODE:.reload_cs      ; CS solo se puede cambiar con un salto lejano
.reload_cs:
    ret
