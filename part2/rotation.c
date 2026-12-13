#include "rotate.h"

#include <stdlib.h>
#include <string.h>

static uint32_t validate(const rotation_job *job)
{
    if (job == NULL || job->tag != LAB_TAG || job->rows != job->cols)
        return LAB_EBADARG;
    if (job->rows > INT32_MAX)
        return LAB_EOVERFLOW;
    return job->rows == 0 || job->data != NULL ? LAB_OK : LAB_EBADARG;
}

rotation_result rotate_ref(const rotation_job *job, rotation_progress progress, void *ctx)
{
    uint32_t status = validate(job);
    if (status != LAB_OK)
        return (rotation_result){status, 0};
    size_t n = job->rows;
    if (n <= 1) {
        if (progress)
            progress(0, ctx);
        return (rotation_result){LAB_OK, 0};
    }

    size_t bytes = n * n * sizeof(*job->data);
    int32_t *output = malloc(bytes);
    if (output == NULL)
        return (rotation_result){LAB_ENOMEM, 0};
    size_t total = n * n - (n % 2);
    size_t done = 0;
    for (size_t row = 0; row < n; ++row) {
        for (size_t col = 0; col < n; ++col) {
            output[col * n + n - 1 - row] = job->data[row * n + col];
            if (n % 2 && row == n / 2 && col == n / 2)
                continue;
            ++done;
            if (progress && done < total && done % LAB_BLOCK == 0)
                progress(done, ctx);
        }
    }
    memcpy(job->data, output, bytes);
    free(output);
    if (progress)
        progress(done, ctx);
    return (rotation_result){LAB_OK, done};
}

/* Process at most 'cycles' adjacent groups of four in the current layer. */
static void rotate_block(int32_t *data, size_t n, size_t layer, size_t col, size_t cycles)
{
    size_t last = n - 1 - layer;
    int32_t *top = data + layer * n + col;
    int32_t *right = data + col * n + last;
    int32_t *bottom = data + last * n + (n - 1 - col);
    int32_t *left = data + (n - 1 - col) * n + layer;
    size_t stride = n * sizeof(*data);
    __asm__ volatile(
        "{.intel_syntax noprefix|}\n"
        ".Lrotate_block_%=:\n\t"
        "mov eax, DWORD PTR [%V[top]]\n\t"
        "mov edx, DWORD PTR [%V[left]]\n\t"
        "mov DWORD PTR [%V[top]], edx\n\t"
        "mov edx, DWORD PTR [%V[bottom]]\n\t"
        "mov DWORD PTR [%V[left]], edx\n\t"
        "mov edx, DWORD PTR [%V[right]]\n\t"
        "mov DWORD PTR [%V[bottom]], edx\n\t"
        "mov DWORD PTR [%V[right]], eax\n\t"
        "add %V[top], 4\n\t"
        "add %V[right], %V[stride]\n\t"
        "sub %V[bottom], 4\n\t"
        "sub %V[left], %V[stride]\n\t"
        "dec %V[cycles]\n\t"
        "jnz .Lrotate_block_%=\n\t"
        "{.att_syntax prefix|}"
        : [top] "+&r"(top), [right] "+&r"(right), [bottom] "+&r"(bottom),
          [left] "+&r"(left), [cycles] "+&r"(cycles)
        : [stride] "r"(stride)
        : "rax", "rdx", "cc", "memory");
}

rotation_result rotate_inline(const rotation_job *job, rotation_progress progress, void *ctx)
{
    uint32_t status = validate(job);
    if (status != LAB_OK)
        return (rotation_result){status, 0};
    size_t n = job->rows;
    size_t done = 0;
    for (size_t layer = 0; layer < n / 2; ++layer) {
        size_t last = n - 1 - layer;
        for (size_t col = layer; col < last;) {
            size_t cycles = (LAB_BLOCK - done % LAB_BLOCK) / 4;
            if (cycles > last - col)
                cycles = last - col;
            rotate_block(job->data, n, layer, col, cycles);
            col += cycles;
            done += cycles * 4;
            if (progress && done % LAB_BLOCK == 0)
                progress(done, ctx);
        }
    }
    if (progress && (done == 0 || done % LAB_BLOCK != 0))
        progress(done, ctx);
    return (rotation_result){LAB_OK, done};
}
