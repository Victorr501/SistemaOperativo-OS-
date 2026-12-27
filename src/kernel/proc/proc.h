// Cimientos de multiprogramación: tareas del kernel con cambio cooperativo

#ifndef PROC_H
#define PROC_H

#include <stdint.h>

#define PROC_MAX 8      // Tareas simultáneas, incluida la inicial

typedef enum {
    PROC_FREE,          // Hueco sin usar
    PROC_READY,
    PROC_RUNNING,
    PROC_BLOCKED
} ProcState;

// Bloque de control de una tarea. esp y ebp deben ir primero: los usa switch.asm.
typedef struct {
    uint32_t esp;       // Válidos mientras la tarea no se está ejecutando
    uint32_t ebp;
    uint32_t pid;
    ProcState state;
    uint32_t cr3;       // Page Directory: por ahora, el del kernel para todas
    uint32_t esp0;      // Extremo superior de su pila del kernel
} Pcb;

typedef void (*ProcEntry)(void);

// Convierte la ejecución actual en la tarea 0. Debe llamarse después de timer_init(),
// tss_init() y paging_init().
void proc_init(void);

// Crea una tarea lista para ejecutarse. Termina cuando entry vuelve.
// Devuelve su PID, o -1 si no hay hueco o memoria.
int proc_create(ProcEntry entry);

const Pcb *proc_current(void);

// Cede la CPU a la siguiente tarea lista. Vuelve cuando le toque otra vez a esta.
void proc_yield(void);

// Cede la CPU solo si la tarea ha agotado su turno, que mide el temporizador
void proc_yield_if_expired(void);

// Duerme la tarea actual hasta que otra llame a proc_wake(). La tarea 0 no puede dormir:
// devuelve -1.
int proc_block(void);
int proc_wake(uint32_t pid);

// Pasa al anillo 3 y no vuelve. El código y la pila deben estar en páginas PAGE_USER.
// Las interrupciones que lleguen usarán la pila del kernel de la tarea (esp0).
void proc_enter_user(uint32_t entry, uint32_t user_stack) __attribute__((noreturn));

#endif
