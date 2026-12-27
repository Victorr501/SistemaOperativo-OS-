// Temporizador PIT 8254: pulso periódico por la IRQ0

#ifndef TIMER_H
#define TIMER_H

#include <stdint.h>

#define TIMER_HZ 100    // Un tick cada 10 ms

typedef void (*TimerCallback)(void);

// Debe llamarse después de interrupts_init(). Los ticks solo avanzan con las
// interrupciones habilitadas.
void timer_init(void);

uint32_t timer_ticks(void);

// Indica si han pasado al menos ms milisegundos desde start, un valor de timer_ticks()
int timer_expired(uint32_t start, uint32_t ms);

// Función que se ejecuta en cada tick, dentro de la interrupción. Solo puede haber una.
void timer_set_callback(TimerCallback callback);

#endif
