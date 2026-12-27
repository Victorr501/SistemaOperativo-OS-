[BITS 32]
[global isr_table]
[extern interrupt_dispatch]

VECTOR_COUNT equ 48                 ; 32 excepciones + 16 IRQ, igual que en interrupts.c
KERNEL_DATA  equ 0x10               ; Igual que en gdt.h

section .text

; Excepción o IRQ sin código de error: se apila un 0 para que el marco sea siempre igual
%macro ISR_NO_ERROR 1
isr_%1:
    push dword 0
    push dword %1
    jmp isr_common
%endmacro

; Excepción en la que la CPU ya ha apilado un código de error
%macro ISR_ERROR 1
isr_%1:
    push dword %1
    jmp isr_common
%endmacro

%assign vector 0
%rep VECTOR_COUNT
    %if vector == 8 || (vector >= 10 && vector <= 14) || vector == 17 || vector == 21 || vector == 29 || vector == 30
        ISR_ERROR vector
    %else
        ISR_NO_ERROR vector
    %endif
    %assign vector vector + 1
%endrep

; CS y SS los cambia la CPU; el resto puede traer los segmentos de un programa de anillo 3
isr_common:
    pusha
    push ds
    push es
    push fs
    push gs
    mov ax, KERNEL_DATA
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    cld                             ; El código en C da por hecho que DF = 0
    push esp                        ; Puntero al InterruptFrame
    call interrupt_dispatch
    add esp, 4
    pop gs
    pop fs
    pop es
    pop ds
    popa
    add esp, 8                      ; Descartar el vector y el código de error
    iret

section .rodata

; Direcciones de los manejadores, en orden de vector, para rellenar la IDT
isr_table:
%assign vector 0
%rep VECTOR_COUNT
    dd isr_ %+ vector
    %assign vector vector + 1
%endrep
