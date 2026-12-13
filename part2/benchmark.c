#define _POSIX_C_SOURCE 200809L
#include "rng.h"
#include "rotate.h"

#include <stdio.h>
#include <stdlib.h>
#include <time.h>

typedef rotation_result (*rotation_fn)(const rotation_job *, rotation_progress, void *);
static volatile int32_t observed;

static double now(void)
{
    struct timespec time;
    if (clock_gettime(CLOCK_MONOTONIC, &time) != 0)
        exit(1);
    return (double)time.tv_sec + (double)time.tv_nsec * 1e-9;
}

static void measure(const char *name, rotation_fn rotate, const rotation_job *job, size_t repeats)
{
    double samples[5];
    if (rotate(job, NULL, NULL).status != LAB_OK)
        exit(1);
    for (size_t sample = 0; sample < 5; ++sample) {
        double start = now();
        for (size_t i = 0; i < repeats; ++i)
            if (rotate(job, NULL, NULL).status != LAB_OK)
                exit(1);
        samples[sample] = (now() - start) * 1e6 / repeats;
        observed = job->data[sample];
    }
    for (size_t i = 1; i < 5; ++i) {
        double value = samples[i];
        size_t j = i;
        while (j > 0 && value < samples[j - 1]) {
            samples[j] = samples[j - 1];
            --j;
        }
        samples[j] = value;
    }
    printf("%s %zu: %.2f us (%.2f to %.2f)\n", name, job->rows,
           samples[2], samples[0], samples[4]);
}

static size_t read_size(const char *text, size_t max)
{
    char *end;
    unsigned long long value = strtoull(text, &end, 10);
    if (text == end || *end != '\0' || value > max)
        return 0;
    return (size_t)value;
}

int main(int argc, char **argv)
{
    size_t n = argc == 3 ? read_size(argv[1], INT32_MAX) : 0;
    size_t repeats = argc == 3 ? read_size(argv[2], 1000000) : 0;
    if (n < 3 || repeats == 0) {
        fputs("usage: benchmark N REPEATS (N >= 3, 1 <= REPEATS <= 1000000)\n", stderr);
        return 1;
    }
    int32_t *data = malloc(n * n * sizeof(*data));
    if (data == NULL)
        return 1;
    uint64_t seed = 1;
    for (size_t i = 0; i < n * n; ++i)
        data[i] = rng_int32(&seed, -100, 100);
    rotation_job job = {LAB_TAG, n, n, data};
    measure("asm", rotate_asm, &job, repeats);
    measure("inline", rotate_inline, &job, repeats);
    measure("ref", rotate_ref, &job, repeats);
    free(data);
    return 0;
}
