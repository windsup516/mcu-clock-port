#include "hold.h"

void hold_reset(Hold *g)
{
    g->left_ms = 0;
    g->tracking = false;
    g->fired = false;
}

bool hold_sample(Hold *g, uint32_t elapsed_ms, bool high)
{
    if (!high) {
        hold_reset(g);
        return false;
    }
    if (!g->tracking) {
        g->left_ms = UINT32_C(30);
        g->tracking = true;
        return false;
    }
    if (g->fired)
        return false;
    if (elapsed_ms < g->left_ms) {
        g->left_ms -= elapsed_ms;
        return false;
    }
    g->left_ms = 0;
    g->fired = true;
    return true;
}
