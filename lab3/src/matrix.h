#ifndef MATRIX_H
#define MATRIX_H

#include <stddef.h>
#include <stdint.h>

int64_t matrix_trace(const int32_t *m, size_t n);
int64_t matrix_sum(const int32_t *m, size_t count);
int32_t matrix_max(const int32_t *m, size_t count);

#endif
