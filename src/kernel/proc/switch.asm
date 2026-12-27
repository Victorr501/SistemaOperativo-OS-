[BITS 32]
[global switch_context]
[global proc_enter_user]

PCB_ESP equ 0                       ; Posiciones de los campos de Pcb (proc.h)
PCB_EBP equ 4

USER_CODE equ 0x18 | 3              ; Selectores de gdt.h, con anillo 3
USER_DATA equ 0x20 | 3

section .text

; void switch_context(Pcb *from, const Pcb *to)
; eax, ecx y edx no se guardan: en C, los conserva quien llama
switch_context:
    mov eax, [esp + 4]              ; from
    mov edx, [esp + 8]              ; to

    push ebx
    push esi
    push edi
    pushfd
    mov [eax + PCB_ESP], esp
    mov [eax + PCB_EBP], ebp

    ; A partir de aquí la pila es la de la otra tarea
    mov esp, [edx + PCB_ESP]
    mov ebp, [edx + PCB_EBP]
    popfd
    pop edi
    pop esi
    pop ebx
    ret                             ; Vuelve adonde la otra tarea llamó a switch_context

; void proc_enter_user(uint32_t entry, uint32_t user_stack)
; iret es la forma de bajar de privilegio: se simula el regreso de una interrupción
proc_enter_user:
    mov ecx, [esp + 4]              ; entry
    mov edx, [esp + 8]              ; user_stack

    cli
    mov ax, USER_DATA
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax

    push dword USER_DATA            ; SS
    push edx                        ; ESP
    push dword 0x202                ; EFLAGS con las interrupciones habilitadas
    push dword USER_CODE            ; CS
    push ecx                        ; EIP

    ; No dejar valores del kernel en los registros
    xor eax, eax
    xor ebx, ebx
    xor ecx, ecx
    xor edx, edx
    xor esi, esi
    xor edi, edi
    xor ebp, ebp
    iret
