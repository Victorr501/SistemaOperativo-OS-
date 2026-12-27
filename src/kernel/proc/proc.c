#include "proc.h"
#include "arch/interrupts.h"
#include "arch/tss.h"
#include "drivers/timer/timer.h"
#include "mm/paging.h"

#include <stddef.h>

#define TURN_TICKS     5        // 50 ms
#define EFLAGS_DEFAULT 0x202    // Interrupciones habilitadas y bit 1, siempre a 1

// Definida en switch.asm. Guarda el estado en from y continúa por donde se quedó to.
void switch_context(Pcb *from, const Pcb *to);

static Pcb processes[PROC_MAX];     // La posición 0 es siempre la tarea inicial
static Pcb *current = NULL;
static uint32_t next_pid = 0;
static uint32_t turn_ticks = 0;
static volatile int turn_expired = 0;

// Se ejecuta dentro de la IRQ0: solo anota que toca cambiar
static void on_tick(void) {
    turn_ticks++;
    if (turn_ticks >= TURN_TICKS) {
        turn_expired = 1;
    }
}

static Pcb *next_ready(void) {
    uint32_t index = (uint32_t)(current - processes);

    for (uint32_t i = 1; i < PROC_MAX; i++) {
        Pcb *candidate = &processes[(index + i) % PROC_MAX];
        if (candidate->state == PROC_READY) {
            return candidate;
        }
    }

    return NULL;
}

// Cambia a la siguiente tarea y deja la actual en el estado indicado
static void switch_to_next(ProcState state) {
    int were_enabled = interrupts_save();
    Pcb *previous = current;
    Pcb *next = next_ready();

    turn_ticks = 0;
    turn_expired = 0;

    if (next != NULL) {
        previous->state = state;
        next->state = PROC_RUNNING;
        current = next;

        tss_set_esp0(next->esp0);
        if (next->cr3 != previous->cr3) {
            paging_switch_directory(next->cr3);
        }
        switch_context(previous, next);
    }

    interrupts_restore(were_enabled);
}

// Primera función de toda tarea. Su dirección de entrada llega en la pila, como argumento.
static void proc_start(ProcEntry entry) {
    entry();

    // El hueco conserva su pila para la próxima tarea. Aún se usa hasta completar el
    // cambio, pero nadie puede ocuparla antes: solo hay una tarea en ejecución.
    // La tarea 0 nunca duerme ni termina, así que siempre hay a quién ceder.
    switch_to_next(PROC_FREE);

    for (;;) {
        interrupts_wait();
    }
}

void proc_init(void) {
    current = &processes[0];
    current->pid = next_pid++;
    current->state = PROC_RUNNING;
    current->cr3 = paging_current_directory();
    current->esp0 = tss_get_esp0();

    timer_set_callback(on_tick);
}

int proc_create(ProcEntry entry) {
    Pcb *process = NULL;

    for (uint32_t i = 1; i < PROC_MAX && process == NULL; i++) {
        if (processes[i].state == PROC_FREE) {
            process = &processes[i];
        }
    }
    if (process == NULL || entry == NULL) {
        return -1;
    }

    if (process->esp0 == 0) {
        process->esp0 = paging_alloc_stack();
        if (process->esp0 == 0) {
            return -1;
        }
    }

    // La pila se prepara como si la tarea ya hubiera pasado por switch_context
    uint32_t *stack = (uint32_t *)process->esp0;
    *--stack = (uint32_t)entry;         // Argumento de proc_start
    *--stack = 0;                       // Dirección de retorno: no se usa
    *--stack = (uint32_t)proc_start;    // Adonde salta el ret de switch_context
    *--stack = 0;                       // ebx
    *--stack = 0;                       // esi
    *--stack = 0;                       // edi
    *--stack = EFLAGS_DEFAULT;

    process->esp = (uint32_t)stack;
    process->ebp = 0;
    process->pid = next_pid++;
    process->cr3 = processes[0].cr3;
    process->state = PROC_READY;
    return (int)process->pid;
}

const Pcb *proc_current(void) {
    return current;
}

void proc_yield(void) {
    switch_to_next(PROC_READY);
}

void proc_yield_if_expired(void) {
    if (turn_expired) {
        proc_yield();
    }
}

int proc_block(void) {
    if (current == &processes[0]) {
        return -1;
    }

    switch_to_next(PROC_BLOCKED);
    return 0;
}

int proc_wake(uint32_t pid) {
    for (uint32_t i = 0; i < PROC_MAX; i++) {
        if (processes[i].pid == pid && processes[i].state == PROC_BLOCKED) {
            processes[i].state = PROC_READY;
            return 0;
        }
    }

    return -1;
}
