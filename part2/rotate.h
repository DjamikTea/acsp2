#ifndef ROTATE_H
#define ROTATE_H

#define LAB_TAG 1
#define LAB_OK 0
#define LAB_EEMPTY 1
#define LAB_EOVERFLOW 2
#define LAB_EBADARG 3
#define LAB_ENOMEM 4
#define LAB_BLOCK 4096

#define JOB_TAG 0
#define JOB_ROWS 8
#define JOB_COLS 16
#define JOB_DATA 24

#ifndef __ASSEMBLER__
#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint32_t tag;
    size_t rows, cols;
    int32_t *data;
} rotation_job;

typedef struct {
    uint32_t status;
    size_t moved;
} rotation_result;

_Static_assert(offsetof(rotation_job, tag) == JOB_TAG, "tag offset");
_Static_assert(offsetof(rotation_job, rows) == JOB_ROWS, "rows offset");
_Static_assert(offsetof(rotation_job, cols) == JOB_COLS, "cols offset");
_Static_assert(offsetof(rotation_job, data) == JOB_DATA, "data offset");
_Static_assert(sizeof(rotation_result) == 16 && offsetof(rotation_result, moved) == 8,
               "result returned in two registers");

typedef void (*rotation_progress)(size_t done, void *ctx);

/* All implementations replace data with the clockwise rotation on success.
 * The callback receives the cumulative element count, including 0 for n <= 1.
 * Errors leave data untouched and do not call the callback.
 */
rotation_result rotate_asm(const rotation_job *job, rotation_progress progress, void *ctx);
rotation_result rotate_inline(const rotation_job *job, rotation_progress progress, void *ctx);
rotation_result rotate_ref(const rotation_job *job, rotation_progress progress, void *ctx);
#endif

#endif
