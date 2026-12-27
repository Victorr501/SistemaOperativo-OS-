#include "timer.h"
#include "arch/interrupts.h"
#include "arch/io.h"

#include <stddef.h>

#define TIMER_IRQ     0
#define PIT_CHANNEL0  0x40
#define PIT_COMMAND   0x43
#define PIT_RATE_MODE 0x34      // Canal 0, byte bajo y alto, modo 2 (pulso periódico)
#define PIT_FREQUENCY 1193182   // Hz del reloj interno

#define MS_PER_TICK (1000 / TIMER_HZ)

static volatile uint32_t ticks = 0;
static TimerCallback tick_callback = NULL;

static void timer_irq(const InterruptFrame *frame) {
    (void)frame;
    ticks++;

    if (tick_callback != NULL) {
        tick_callback();
    }
}

void timer_init(void) {
    uint32_t divisor = PIT_FREQUENCY / TIMER_HZ;

    interrupts_register(IRQ_BASE + TIMER_IRQ, timer_irq);
    outb(PIT_COMMAND, PIT_RATE_MODE);
    outb(PIT_CHANNEL0, (uint8_t)(divisor & 0xFF));
    outb(PIT_CHANNEL0, (uint8_t)(divisor >> 8));
    irq_unmask(TIMER_IRQ);
}

uint32_t timer_ticks(void) {
    return ticks;
}

int timer_expired(uint32_t start, uint32_t ms) {
    // La resta sin signo sigue siendo correcta cuando el contador vuelve a 0.
    // Se suma un tick porque el primero puede llegar enseguida.
    return ticks - start >= ms / MS_PER_TICK + 1;
}

void timer_set_callback(TimerCallback callback) {
    tick_callback = callback;
}
