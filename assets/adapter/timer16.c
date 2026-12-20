#include "timer16.h"

void timer16_reset(Timer16 *s, uint16_t tick)
{
    hold_reset(&s->gate);
    s->last_tick = tick;
}

bool timer16_sample(Timer16 *s, uint16_t tick, bool high)
{
    /* Reduce modulo the hardware counter width before converting to ms.
     * The largest legal interval, 65535 ticks, fits in uint32_t. */
    const uint16_t delta = (uint16_t)(tick - s->last_tick);
    s->last_tick = tick;
    return hold_sample(&s->gate, (uint32_t)delta * UINT32_C(10), high);
}
