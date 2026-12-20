#ifndef HOLD_GATE_H
#define HOLD_GATE_H
#include <stdbool.h>
#include <stdint.h>

/* Each independent input owns one gate. Initialise before the first sample. */
typedef struct {
    uint32_t left_ms;
    bool tracking;
    bool fired;
} Hold;

void hold_reset(Hold *g);
/* Elapsed time since the previous sample. Ignored at the first observed high.
 * Return a single pulse for a continuous high of at least 30 ms. */
bool hold_sample(Hold *g, uint32_t elapsed_ms, bool high);
#endif
