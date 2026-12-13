#ifndef INPUT_H
#define INPUT_H

#include <stddef.h>
#include <stdint.h>

typedef enum { INPUT_RNG, INPUT_CONSOLE, INPUT_FILE } input_method;

typedef struct {
    int32_t *m;
    size_t n;
} matrix;

int input_parse(const char *s, input_method *out);

int matrix_load_rng(matrix *out, size_t n, int32_t min, int32_t max, uint64_t seed);
int matrix_load_console(matrix *out);
int matrix_load_file(matrix *out, const char *path);

void matrix_print(const matrix *m);
void matrix_free(matrix *m);

#endif
