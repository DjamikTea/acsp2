#ifndef ROTATION_RNG_H
#define ROTATION_RNG_H

#include <stdint.h>

static inline uint64_t rng_next(uint64_t *state)
{
    uint64_t x = (*state += UINT64_C(0x9e3779b97f4a7c15));
    x = (x ^ (x >> 30)) * UINT64_C(0xbf58476d1ce4e5b9);
    x = (x ^ (x >> 27)) * UINT64_C(0x94d049bb133111eb);
    return x ^ (x >> 31);
}

static inline int32_t rng_int32(uint64_t *state, int32_t min, int32_t max)
{
    uint64_t width = (uint64_t)((int64_t)max - min + 1);
    uint64_t threshold = -width % width;
    uint64_t value;
    do {
        value = rng_next(state);
    } while (value < threshold);
    return (int32_t)((int64_t)min + (int64_t)(value % width));
}

#endif
