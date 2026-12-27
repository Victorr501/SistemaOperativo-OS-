[BITS 16]                           ; La Bios arranca siempre en Modo Real de 16 bits
[ORG 0x7C00]                        ; La Bios carga este sector en la dirección física 0x7C00

KERNEL_OFFSET equ 0x10000
MEMORY_MAP equ 0x500                ; Mapa de memoria para el PMM: número de entradas (4 bytes)
MEMORY_MAP_ENTRIES equ 0x504        ; y las entradas E820, de 20 bytes cada una
MEMORY_MAP_MAX equ 32
SMAP equ 0x534D4150                 ; Firma "SMAP" que exige INT 0x15, EAX=0xE820
MAX_BLOCK equ 64                    ; 64 sectores = 32 KiB: ningún bloque cruza un límite de 64 KiB

; El Makefile calcula KERNEL_SECTORS a partir del tamaño real de kernel.bin
%ifndef KERNEL_SECTORS
    %error "Falta KERNEL_SECTORS: compila con make"
%endif

start:
    ; Inicializar registros de segmento a 0 para evitar direcciones basura
    xor ax, ax                      ; AX = 0
    mov ds, ax                      ; Data Segment = 0
    mov es, ax                      ; Extra Segement = 0
    mov ss, ax                      ; Stack Segment = 0
    mov sp, 0x7C00                  ; La pila crece hacia abajo desde 0x7C00 sin pisar el código

    mov [BOOT_DRIVE], dl

    call detect_memory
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

; Guarda en MEMORY_MAP qué zonas de RAM existen: en modo protegido ya no se puede
; preguntar a la BIOS. Si no admite la llamada, el mapa queda con 0 entradas.
detect_memory:
    xor ebx, ebx                    ; 0 = empezar por la primera entrada
    mov [MEMORY_MAP], ebx
    mov di, MEMORY_MAP_ENTRIES
.next_entry:
    mov eax, 0xE820
    mov edx, SMAP
    mov ecx, 20
    int 0x15
    jc .done
    cmp eax, SMAP
    jne .done
    inc word [MEMORY_MAP]
    add di, 20
    test ebx, ebx                   ; 0 = era la última entrada
    jz .done
    cmp word [MEMORY_MAP], MEMORY_MAP_MAX
    jb .next_entry
.done:
    ret

; Carga los KERNEL_SECTORS sectores del kernel en KERNEL_OFFSET mediante lectura LBA
load_kernel:
    ; Comprobar que la BIOS admite las extensiones de disco (LBA)
    mov ah, 0x41
    mov bx, 0x55AA
    mov dl, [BOOT_DRIVE]
    int 0x13
    jc disk_error
    cmp bx, 0xAA55
    jne disk_error
    test cl, 1                      ; Bit 0: admite el paquete de lectura (AH=0x42)
    jz disk_error

.next_block:
    mov ax, [sectors_left]
    test ax, ax
    jz .done

    ; Leer como máximo MAX_BLOCK sectores en cada llamada
    cmp ax, MAX_BLOCK
    jbe .read
    mov ax, MAX_BLOCK
.read:
    mov [dap_count], ax
    push ax                         ; La BIOS puede modificar dap_count

    mov ah, 0x42
    mov dl, [BOOT_DRIVE]
    mov si, dap
    int 0x13
    pop ax                          ; POP no altera el flag de acarreo (CF)
    jc disk_error

    ; Avanzar al siguiente bloque
    sub [sectors_left], ax
    add [dap_lba], ax
    shl ax, 5                       ; 1 sector = 512 bytes = 32 párrafos de 16 bytes
    add [dap_segment], ax
    jmp .next_block

.done:
    ret

; Muestra un mensaje de error mediante la BIOS y detiene el arranque
disk_error:
    cld
    mov si, disk_error_msg
.next_char:
    lodsb
    test al, al
    jz .halt
    mov ah, 0x0E
    mov bx, 0x0007
    int 0x10
    jmp .next_char
.halt:
    cli
    hlt
    jmp .halt

disk_error_msg db "Error al cargar el kernel", 0

sectors_left dw KERNEL_SECTORS

; Paquete de dirección de disco (DAP) que usa INT 0x13, AH=0x42
align 4
dap:
    db 0x10                         ; Tamaño del paquete
    db 0
dap_count:
    dw 0                            ; Sectores que se leen en este bloque
    dw 0                            ; Desplazamiento de destino
dap_segment:
    dw KERNEL_OFFSET >> 4           ; Segmento de destino
dap_lba:
    dq 1                            ; Primer sector del kernel (el 0 es el bootloader)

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