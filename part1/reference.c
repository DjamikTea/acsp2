#include <stdint.h>

uint8_t count_bits(uint32_t value)
{
    unsigned count = 0;
    for (unsigned i = 0; i < 32; ++i)
        count += (value >> i) & 1u;
    return (uint8_t)count;
}
