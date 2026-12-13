#include "input.h"
#include "debug.h"
#include "rng.h"

#include <inttypes.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int input_parse(const char *s, input_method *out)
{
    if (strcmp(s, "rng") == 0) {
        *out = INPUT_RNG;
        return 0;
    }
    if (strcmp(s, "console") == 0) {
        *out = INPUT_CONSOLE;
        return 0;
    }
    if (strcmp(s, "file") == 0) {
        *out = INPUT_FILE;
        return 0;
    }
    fprintf(stderr, "error: unknown input '%s' (rng|console|file)\n", s);
    return -1;
}

static int alloc_matrix(size_t n, int32_t **out)
{
    *out = NULL;
    if (n == 0)
        return 0;
    if (n > (SIZE_MAX / sizeof(int32_t)) / n) {
        fprintf(stderr, "error: n = %zu too large: n*n*4 overflows size_t\n",
                n);
        return -1;
    }
    *out = malloc(n * n * sizeof **out);
    if (*out == NULL) {
        fprintf(stderr, "error: malloc(%zu bytes) failed\n",
                n * n * sizeof **out);
        return -1;
    }
    return 0;
}

static int read_n(FILE *f, size_t *n, const char *where)
{
    long long v;
    if (fscanf(f, "%lld", &v) != 1 || v < 0) {
        fprintf(stderr, "error: bad matrix size in %s\n", where);
        return -1;
    }
    *n = (size_t)v;
    return 0;
}

static int read_elems(FILE *f, int32_t *m, size_t count, const char *where)
{
    if (m == NULL)
        return -1;
    for (size_t i = 0; i < count; i++) {
        long long v;
        if (fscanf(f, "%lld", &v) != 1 || v < INT32_MIN || v > INT32_MAX) {
            fprintf(stderr, "error: element %zu in %s: expected int32\n",
                    i, where);
            return -1;
        }
        m[i] = (int32_t)v;
    }
    return 0;
}

int matrix_load_rng(matrix *out, size_t n, int32_t min, int32_t max, uint64_t seed)
{
    if (alloc_matrix(n, &out->m) != 0)
        return -1;
    out->n = n;
    uint64_t state = seed;
    for (size_t i = 0; i < n * n; i++)
        out->m[i] = rng_int32(&state, min, max);
    DBG("rng: n=%zu range=[%" PRId32 ",%" PRId32 "] seed=%" PRIu64 "\n",
         n, min, max, seed);
    return 0;
}

int matrix_load_console(matrix *out)
{
    size_t n;
    printf("n: ");
    fflush(stdout);
    if (read_n(stdin, &n, "console") != 0)
        return -1;
    if (alloc_matrix(n, &out->m) != 0)
        return -1;
    out->n = n;
    if (n == 0)
        return 0;
    printf("%zu elements (int32):\n", n * n);
    if (read_elems(stdin, out->m, n * n, "console") != 0) {
        matrix_free(out);
        return -1;
    }
    DBG("console: n=%zu\n", n);
    return 0;
}

int matrix_load_file(matrix *out, const char *path)
{
    FILE *f = fopen(path, "r");
    if (f == NULL) {
        fprintf(stderr, "error: cannot open '%s'\n", path);
        return -1;
    }
    size_t n;
    if (read_n(f, &n, path) != 0) {
        fclose(f);
        return -1;
    }
    if (alloc_matrix(n, &out->m) != 0) {
        fclose(f);
        return -1;
    }
    out->n = n;
    if (n == 0) {
        fclose(f);
        return 0;
    }
    if (read_elems(f, out->m, n * n, path) != 0) {
        fclose(f);
        matrix_free(out);
        return -1;
    }
    fclose(f);
    DBG("file '%s': n=%zu\n", path, n);
    return 0;
}

void matrix_print(const matrix *m)
{
    for (size_t i = 0; i < m->n; i++) {
        for (size_t j = 0; j < m->n; j++)
            printf("%" PRId32 " ", m->m[i * m->n + j]);
        printf("\n");
    }
}

void matrix_free(matrix *m)
{
    free(m->m);
    m->m = NULL;
    m->n = 0;
}
