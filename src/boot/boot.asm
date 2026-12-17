[BITS 16]                           ; La Bios arranca siempre en Modo Real de 16 bits
[ORG 0x7C00]                        ; La Bios carga este sector en la dirección física 0x7C00

KERNEL_OFFSET equ 0x10000

start:
    ; Inicializar registros de segmento a 0 para evitar direcciones basura
    xor ax, ax                      ; AX = 0
    mov ds, ax                      ; Data Segment = 0
    mov es, ax                      ; Extra Segement = 0
    mov ss, ax                      ; Stack Segment = 0
    mov sp, 0x7C00                  ; La pila crece hacia abajo desde 0x7C00 sin pisar el código

    mov [BOOT_DRIVE], dl

    call load_kernel

    ; Desactivar insterrupciones antes de cambiar de modo
    cli

    ; Activa línea A20
    in al, 0x92
    or al, 2
    out 0x92, al

    ; Cargar la GDT
    lgdt [gdt_descriptor]

    ; Poner al 1 el bit 0 (PE) de CR0 para entrar en Modo Protegido
    mov eax, cr0
    or eax, 0x1
    mov cr0, eax

    ; Far Jump: vacía la caché de instrucciones de 16 bits y salta a 32 bits
    jmp CODE_SEG:init_pm

load_kernel:
    mov ax, 0x1000
    mov es, ax
    xor bx, bx

    mov ah, 0x02
    mov al, 2
    mov ch, 0x00
    mov dh, 0x00
    mov cl, 0x02
    mov dl, [BOOT_DRIVE]
    int 0x13

    jc disk_error
    ret 

disk_error:
    jmp $

BOOT_DRIVE db 0

gdt_start:
    ; Descriptor Nulo obligatorio (8 bytes en cero)
    dd 0x0
    dd 0x0

gdt_code:
    ; Segmento de código: base=0, limite = 4GB, 32 bits, ejecutable
    dw 0xFFFF
    dw 0x0
    db 0x0
    db 10011010b
    db 11001111b
    db 0x0

gdt_data:
    ; Segmento de Datos: base=0, limite=4GB, 32 bits, lectura/escritura
    dw 0xFFFF
    dw 0x0
    db 0x0
    db 10010010b
    db 11001111b
    db 0x0

gdt_end:


gdt_descriptor:
    dw gdt_end - gdt_start - 1
    dd gdt_start

CODE_SEG equ gdt_code - gdt_start
DATA_SEG equ gdt_data - gdt_start

[BITS 32]
init_pm:
    ; Actualizar los registros de segmento al selector de datos
    mov ax, DATA_SEG
    mov ds, ax
    mov ss, ax
    mov es, ax
    mov fs, ax
    mov gs, ax

    ; Colocar la nueva pila en una zona libre segura
    mov ebp, 0x90000
    mov esp, ebp

    call KERNEL_OFFSET

    hlt
    jmp $

; final del programa
times 510 - ($ - $$) db 0
dw 0xAA55