#include <stddef.h>
#include <stdint.h>

#define SUM(name, type)                                      \
    uint64_t name(const uint32_t *data, type n)               \
    {                                                         \
        uint64_t sum = 0;                                     \
        for (type i = 0; i < n; ++i)                          \
            sum += data[2 * i];                               \
        return sum;                                           \
    }

SUM(sum_int, int)
SUM(sum_unsigned, unsigned)
SUM(sum_size, size_t)
