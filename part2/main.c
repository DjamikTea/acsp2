#include "rotate.h"
#include "rng.h"

#include <errno.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef rotation_result (*rotation_fn)(const rotation_job *, rotation_progress, void *);

typedef struct {
    size_t rows, cols;
    int32_t min, max;
    uint64_t seed;
    rotation_fn rotate;
    int quiet;
} options;

static int parse_u64(const char *text, uint64_t *value)
{
    char *end;
    if (*text < '0' || *text > '9')
        return 0;
    errno = 0;
    *value = strtoull(text, &end, 10);
    return errno == 0 && *end == '\0';
}

static int parse_i32(const char *text, int32_t *value)
{
    char *end;
    errno = 0;
    long long parsed = strtoll(text, &end, 10);
    if (errno || end == text || *end != '\0' || parsed < INT32_MIN || parsed > INT32_MAX)
        return 0;
    *value = (int32_t)parsed;
    return 1;
}

static int parse_options(int argc, char **argv, options *opt)
{
    if (argc < 2)
        return 0;
    uint64_t n;
    if (!parse_u64(argv[1], &n))
        return 0;
    *opt = (options){n, n, -9, 9, (uint64_t)time(NULL), rotate_asm, 0};

    for (int i = 2; i < argc; ++i) {
        const char *name = argv[i];
        if (strcmp(name, "--quiet") == 0) {
            opt->quiet = 1;
            continue;
        }
        if (++i == argc)
            return 0;
        const char *value = argv[i];
        if (strcmp(name, "--cols") == 0) {
            if (!parse_u64(value, &n))
                return 0;
            opt->cols = n;
        } else if (strcmp(name, "--min") == 0) {
            if (!parse_i32(value, &opt->min))
                return 0;
        } else if (strcmp(name, "--max") == 0) {
            if (!parse_i32(value, &opt->max))
                return 0;
        } else if (strcmp(name, "--seed") == 0) {
            if (!parse_u64(value, &opt->seed))
                return 0;
        } else if (strcmp(name, "--impl") == 0) {
            if (strcmp(value, "asm") == 0)
                opt->rotate = rotate_asm;
            else if (strcmp(value, "inline") == 0)
                opt->rotate = rotate_inline;
            else if (strcmp(value, "ref") == 0)
                opt->rotate = rotate_ref;
            else
                return 0;
        } else {
            return 0;
        }
    }
    return opt->min <= opt->max;
}

static void print_matrix(const rotation_job *job)
{
    for (size_t r = 0; r < job->rows; ++r)
        for (size_t c = 0; c < job->cols; ++c)
            printf("%" PRId32 "%c", job->data[r * job->cols + c],
                   c + 1 == job->cols ? '\n' : ' ');
}

static int run(const options *opt)
{
    if (opt->rows != opt->cols || opt->rows > INT32_MAX) {
        fprintf(stderr, "error: matrix must be square and its byte size must fit size_t\n");
        return 1;
    }

    size_t count = opt->rows * opt->cols;
    int32_t *data = count ? malloc(count * sizeof(*data)) : NULL;
    if (count && data == NULL) {
        fprintf(stderr, "error: cannot allocate matrix\n");
        return 1;
    }
    uint64_t state = opt->seed;
    for (size_t i = 0; i < count; ++i)
        data[i] = rng_int32(&state, opt->min, opt->max);

    rotation_job job = {LAB_TAG, opt->rows, opt->cols, data};
    printf("seed = %" PRIu64 "\n", opt->seed);
    if (!opt->quiet) {
        puts("before:");
        print_matrix(&job);
    }
    rotation_result result = opt->rotate(&job, NULL, NULL);
    if (result.status == LAB_OK) {
        if (!opt->quiet) {
            puts("after:");
            print_matrix(&job);
        }
        printf("moved = %zu\n", result.moved);
    } else {
        fprintf(stderr, "error: rotation status %" PRIu32 "\n", result.status);
    }
    free(data);
    return result.status != LAB_OK;
}

static void usage(FILE *stream)
{
    fputs("usage: rotate N [--cols N] [--min INT32] [--max INT32] [--seed UINT64]\n"
          "                 [--impl asm|inline|ref] [--quiet]\n", stream);
}

int main(int argc, char **argv)
{
    if (argc == 2 && strcmp(argv[1], "--help") == 0) {
        usage(stdout);
        return 0;
    }
    options opt;
    if (!parse_options(argc, argv, &opt)) {
        usage(stderr);
        return 1;
    }
    return run(&opt);
}
