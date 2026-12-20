#ifndef TIMER16_H
#define TIMER16_H
#include "hold.h"

typedef struct {
    Hold gate;
    uint16_t last_tick;
} Timer16;

/* Reset at startup or after discontinuities (timer resets, long sleeps).
 * The clock is a 100 Hz up-counter that wraps at 65536. Call more often
 * than once per full counter cycle, including when the input is low. */
void timer16_reset(Timer16 *s, uint16_t tick);
bool timer16_sample(Timer16 *s, uint16_t tick, bool high);
#endif
