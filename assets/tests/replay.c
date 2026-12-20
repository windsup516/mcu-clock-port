#include <stdio.h>
#include <stdlib.h>
#include "timer16.h"

/* Independent old-firmware example. It reads a 32-bit millisecond clock
 * and tests absolute timestamps, without using either migrated module. */
typedef struct {
    uint32_t first_ms;
    unsigned state;
} Legacy;

static bool old_poll(Legacy *old, uint32_t ms, bool high)
{
    if (!high) {
        old->state = 0;
    } else if (old->state == 0) {
        old->first_ms = ms;
        old->state = 1;
    } else if (old->state == 1 && (uint32_t)(ms - old->first_ms) >= UINT32_C(30)) {
        old->state = 2;
        return true;
    }
    return false;
}

#define CHECK(e) do { if (!(e)) { \
    fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #e); return EXIT_FAILURE; \
} } while (0)

static uint32_t next_random(uint32_t *s)
{
    *s = *s * UINT32_C(1664525) + UINT32_C(1013904223);
    return *s;
}

int main(void)
{
    Hold g;
    hold_reset(&g);
    CHECK(!hold_sample(&g, UINT32_MAX, true));
    CHECK(!hold_sample(&g, 29u, true));
    CHECK(hold_sample(&g, 1u, true));
    CHECK(!hold_sample(&g, UINT32_MAX, true));
    CHECK(!hold_sample(&g, 0u, false));
    CHECK(!hold_sample(&g, 0u, true));
    CHECK(hold_sample(&g, UINT32_MAX, true));

    Timer16 a, b;
    timer16_reset(&a, 65534u);
    timer16_reset(&b, 40u);
    CHECK(!timer16_sample(&a, 65534u, true));
    CHECK(!timer16_sample(&b, 40u, true));
    CHECK(!timer16_sample(&a, 65535u, true));
    CHECK(!timer16_sample(&a, 0u, true));
    CHECK(!timer16_sample(&b, 42u, false));
    CHECK(timer16_sample(&a, 1u, true));
    CHECK(!timer16_sample(&b, 43u, true));
    CHECK(!timer16_sample(&a, 2u, true));
    timer16_reset(&b, 0u);
    CHECK(!timer16_sample(&b, 1u, true));
    CHECK(!timer16_sample(&b, 3u, true));
    CHECK(timer16_sample(&b, 4u, true));
    CHECK(!timer16_sample(&b, 5u, false));
    CHECK(!timer16_sample(&b, 6u, true));
    CHECK(timer16_sample(&b, 5u, true));  /* 65535 ticks, still in contract */
    puts("PASS 29/30 ms, independent inputs, reset, and largest allowed gap");

    /* Every possible alignment, including a wrap of both clocks.
     * Duplicate timestamps, a bounce, a dropped poll and a held level. */
    static const uint8_t at[]    = {0, 1, 2, 3, 4, 5, 6, 6, 7, 8, 10, 11, 19};
    static const uint8_t level[] = {1, 1, 1, 1, 1, 0, 1, 1, 0, 1,  1,  1,  1};
    const size_t count = sizeof(at) / sizeof(at[0]);
    for (uint32_t start = 0; start <= UINT16_MAX; ++start) {
        Legacy old = {0, 0};
        timer16_reset(&a, (uint16_t)start);
        for (size_t i = 0; i < count; ++i) {
            uint16_t now = (uint16_t)(start + at[i]);
            uint32_t ms = UINT32_MAX - 19u + (uint32_t)at[i] * 10u;
            const bool expected = old_poll(&old, ms, level[i] != 0u);
            const bool actual = timer16_sample(&a, now, level[i] != 0u);
            if (actual != expected || actual != (i == 3u || i == 11u)) {
                fprintf(stderr, "start=%lu sample=%u tick=%u old=%d new=%d\n",
                        (unsigned long)start, (unsigned)i, (unsigned)now, expected, actual);
                return EXIT_FAILURE;
            }
        }
    }
    printf("PASS 65536 timer origins x %u samples = %lu comparisons\n",
           (unsigned)count, 65536ul * (unsigned long)count);

    uint32_t rng = UINT32_C(0xc10c2026);
    uint32_t old_ms = UINT32_MAX - 37u;
    uint16_t tick = 65534u;
    Legacy old = {0, 0};
    timer16_reset(&a, tick);
    for (unsigned long i = 0; i < 100000ul; ++i) {
        const uint32_t bits = next_random(&rng);
        const uint32_t gap = (bits >> 24) == 0 ? 65535u : (bits >> 20) & 7u;
        tick = (uint16_t)(tick + gap);
        old_ms += gap * 10u;
        const bool high = (bits & 0x3000u) != 0;
        CHECK(old_poll(&old, old_ms, high) == timer16_sample(&a, tick, high));
    }
    puts("PASS 100000 variable-interval comparisons");
    return EXIT_SUCCESS;
}
