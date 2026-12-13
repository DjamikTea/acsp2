#include "matrix.h"
#include "input.h"
#include "debug.h"
#include "rotate.h"

#include <ctype.h>
#include <errno.h>
#include <inttypes.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef LOG
static const char *platform(void)
{
#if defined(OS_WINDOWS)
    return "windows";
#elif defined(OS_MACOS)
    return "darwin";
#else
    return "linux";
#endif
}
#endif

static void usage(FILE *out)
{
    fprintf(out,
            "usage: matrix [--input rng|console|file] [--op rotate|trace|sum|max]\n"
            "              [--arg <n|path>] [--min <a>] [--max <b>] "
            "[--seed <s>]\n"
            "  --input      data source (default: rng)\n"
            "  --op         rotate (variant 1), trace, sum or max (default: rotate)\n"
            "  --arg        n for rng (default: 3), path for file\n"
            "  --min/--max  value range for rng (default: full int32)\n"
            "  --seed       SplitMix64 seed (default: time(NULL))\n");
}

static int parse_ll(const char *s, long long *out)
{
    char *end;
    errno = 0;
    if (s == NULL || *s == '\0')
        return 0;
    long long v = strtoll(s, &end, 0);
    if (errno != 0 || *end != '\0')
        return 0;
    *out = v;
    return 1;
}

static int parse_u64(const char *s, uint64_t *out)
{
    char *end;
    if (s == NULL || !isdigit((unsigned char)*s))
        return 0;
    errno = 0;
    unsigned long long v = strtoull(s, &end, 0);
    if (errno != 0 || *end != '\0' || end == s)
        return 0;
    *out = v;
    return 1;
}

int main(int argc, char **argv)
{
    input_method input = INPUT_RNG;
    const char *op = "rotate";
    const char *arg = NULL;
    int32_t min = INT32_MIN, max = INT32_MAX;
    uint64_t seed = (uint64_t)time(NULL);
    long long v;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--help") == 0) {
            usage(stdout);
            return 0;
        } else if (strcmp(argv[i], "--input") == 0 && i + 1 < argc) {
            if (input_parse(argv[++i], &input) != 0)
                return 1;
        } else if (strcmp(argv[i], "--op") == 0 && i + 1 < argc) {
            op = argv[++i];
        } else if (strcmp(argv[i], "--arg") == 0 && i + 1 < argc) {
            arg = argv[++i];
        } else if (strcmp(argv[i], "--min") == 0 && i + 1 < argc) {
            if (!parse_ll(argv[++i], &v) || v < INT32_MIN || v > INT32_MAX) {
                fprintf(stderr, "error: bad min '%s'\n", argv[i]);
                return 1;
            }
            min = (int32_t)v;
        } else if (strcmp(argv[i], "--max") == 0 && i + 1 < argc) {
            if (!parse_ll(argv[++i], &v) || v < INT32_MIN || v > INT32_MAX) {
                fprintf(stderr, "error: bad max '%s'\n", argv[i]);
                return 1;
            }
            max = (int32_t)v;
        } else if (strcmp(argv[i], "--seed") == 0 && i + 1 < argc) {
            if (!parse_u64(argv[++i], &seed)) {
                fprintf(stderr, "error: bad seed '%s'\n", argv[i]);
                return 1;
            }
        } else {
            fprintf(stderr, "error: unknown argument '%s'\n", argv[i]);
            usage(stderr);
            return 1;
        }
    }

    if (strcmp(op, "rotate") != 0 && strcmp(op, "trace") != 0 && strcmp(op, "sum") != 0 &&
        strcmp(op, "max") != 0) {
        fprintf(stderr, "error: unknown op '%s' (rotate|trace|sum|max)\n", op);
        return 1;
    }
    if (min > max) {
        fprintf(stderr, "error: min %" PRId32 " > max %" PRId32 "\n",
                min, max);
        return 1;
    }

    DBG("platform: %s, op=%s\n", platform(), op);

    matrix m = {NULL, 0};
    int rc;
    if (input == INPUT_RNG) {
        uint64_t n = 3;
        if (arg != NULL && !parse_u64(arg, &n)) {
            fprintf(stderr, "error: bad n '%s'\n", arg);
            return 1;
        }
        rc = matrix_load_rng(&m, n, min, max, seed);
    } else if (input == INPUT_CONSOLE) {
        rc = matrix_load_console(&m);
    } else {
        if (arg == NULL) {
            fprintf(stderr, "error: file input requires --arg <path>\n");
            return 1;
        }
        rc = matrix_load_file(&m, arg);
    }
    if (rc != 0)
        return 1;

    matrix_print(&m);

    if (strcmp(op, "rotate") == 0) {
        rotation_job job = {LAB_TAG, m.n, m.n, m.m};
        rotation_result result = rotate_asm(&job, NULL, NULL);
        if (result.status == LAB_OK) {
            puts("rotated:");
            matrix_print(&m);
        } else {
            fprintf(stderr, "error: rotation status %" PRIu32 "\n", result.status);
            rc = 1;
        }
    } else if (strcmp(op, "trace") == 0) {
        printf("trace = %" PRId64 "\n", matrix_trace(m.m, m.n));
    } else if (strcmp(op, "sum") == 0) {
        printf("sum = %" PRId64 "\n", matrix_sum(m.m, m.n * m.n));
    } else {
        printf("max = %" PRId32 "\n", matrix_max(m.m, m.n * m.n));
    }

    matrix_free(&m);
    return rc;
}
