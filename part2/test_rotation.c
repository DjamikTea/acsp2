#define _DEFAULT_SOURCE
#include "rotate.h"
#include "rng.h"

#include <assert.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

typedef rotation_result (*rotation_fn)(const rotation_job *, rotation_progress, void *);
static const rotation_fn implementations[] = {rotate_asm, rotate_inline, rotate_ref};

typedef struct {
    size_t done, calls, error;
} progress_log;

_Static_assert(offsetof(progress_log, calls) == 8 && offsetof(progress_log, error) == 16,
               "callback context layout");
int abi_rotate(const rotation_job *, rotation_progress, void *, rotation_result *);
void hostile(size_t done, void *ctx);

static void record(size_t done, void *ctx)
{
    progress_log *log = ctx;
    assert(done >= log->done && done - log->done <= LAB_BLOCK);
    log->done = done;
    ++log->calls;
}

static void check_result(rotation_result result, uint32_t status, size_t moved)
{
    assert(result.status == status && result.moved == moved);
}

static void compare_all(size_t n, const int32_t *source, int32_t *asm_data, int32_t *inline_data,
                        int32_t *ref_data)
{
    size_t bytes = n * n * sizeof(*source);
    memcpy(asm_data, source, bytes);
    memcpy(inline_data, source, bytes);
    memcpy(ref_data, source, bytes);
    size_t moved = n * n - n % 2;
    int32_t *destinations[] = {asm_data, inline_data, ref_data};
    for (size_t i = 0; i < sizeof implementations / sizeof *implementations; ++i) {
        rotation_job job = {LAB_TAG, n, n, destinations[i]};
        memset((unsigned char *)&job + sizeof(job.tag), 0xa5, JOB_ROWS - sizeof(job.tag));
        progress_log log = {0};
        check_result(implementations[i](&job, record, &log), LAB_OK, moved);
        assert(log.done == moved);
        assert(log.calls == (moved ? (moved + LAB_BLOCK - 1) / LAB_BLOCK : 1));
    }
    assert(memcmp(asm_data, ref_data, bytes) == 0);
    assert(memcmp(inline_data, ref_data, bytes) == 0);
}

static void test_errors(void)
{
    int32_t value = INT32_MIN;
    rotation_job errors[] = {
        {0, 1, 1, &value},
        {LAB_TAG, 0, 1, &value},
        {LAB_TAG, 1, 0, &value},
        {LAB_TAG, 1, 1, NULL},
        {LAB_TAG, SIZE_MAX, SIZE_MAX, &value}
    };
    for (size_t i = 0; i < sizeof implementations / sizeof *implementations; ++i) {
        progress_log log = {0};
        check_result(implementations[i](NULL, record, &log), LAB_EBADARG, 0);
        for (size_t j = 0; j < sizeof errors / sizeof *errors; ++j) {
            uint32_t status = j == 4 ? LAB_EOVERFLOW : LAB_EBADARG;
            check_result(implementations[i](&errors[j], record, &log), status, 0);
        }
        assert(log.calls == 0 && value == INT32_MIN);
        rotation_job empty = {LAB_TAG, 0, 0, NULL};
        check_result(implementations[i](&empty, record, &log), LAB_OK, 0);
        assert(log.calls == 1 && log.done == 0);
    }
}

static void test_known(void)
{
    const int32_t before[] = {INT32_MIN, 0, INT32_MAX, -1, 5, 6, 7, 8, 9};
    const int32_t after[] = {7, -1, INT32_MIN, 8, 5, 0, 9, 6, INT32_MAX};
    for (size_t i = 0; i < sizeof implementations / sizeof *implementations; ++i) {
        int32_t data[9];
        memcpy(data, before, sizeof data);
        rotation_job job = {LAB_TAG, 3, 3, data};
        check_result(implementations[i](&job, NULL, NULL), LAB_OK, 8);
        assert(memcmp(data, after, sizeof data) == 0);
    }
}

static void test_random(uint64_t seed)
{
    int32_t source[256], asm_data[256], inline_data[256], ref_data[256];
    for (size_t trial = 0; trial < 100000; ++trial) {
        size_t n = rng_next(&seed) % 17;
        for (size_t i = 0; i < n * n; ++i)
            source[i] = rng_int32(&seed, INT32_MIN, INT32_MAX);
        compare_all(n, source, asm_data, inline_data, ref_data);
    }
}

static void check_abi(size_t n)
{
    size_t len = n * n;
    int32_t *data = malloc(len * sizeof(*data));
    int32_t *expected = malloc(len * sizeof(*expected));
    assert(data && expected);
    for (size_t i = 0; i < len; ++i)
        data[i] = expected[i] = (int32_t)i;
    rotation_job job = {LAB_TAG, n, n, data};
    rotation_job ref = {LAB_TAG, n, n, expected};
    rotation_result result;
    progress_log log = {0};
    size_t moved = len - n % 2;
    assert(abi_rotate(&job, hostile, &log, &result) == 0);
    check_result(result, LAB_OK, moved);
    check_result(rotate_ref(&ref, NULL, NULL), LAB_OK, moved);
    assert(log.error == 0 && log.done == moved);
    assert(log.calls == (moved + LAB_BLOCK - 1) / LAB_BLOCK);
    assert(memcmp(data, expected, len * sizeof(*data)) == 0);
    free(expected);
    free(data);
}

static void test_guard_pages(void)
{
    size_t page = (size_t)sysconf(_SC_PAGESIZE);
    char *mapping = mmap(NULL, 3 * page, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    assert(mapping != MAP_FAILED);
    assert(mprotect(mapping + page, page, PROT_READ | PROT_WRITE) == 0);
    const size_t n = 15;
    for (size_t side = 0; side < 2; ++side) {
        size_t offset = side ? 2 * page - n * n * sizeof(int32_t) : page;
        int32_t *data = (int32_t *)(mapping + offset);
        for (size_t impl = 0; impl < sizeof implementations / sizeof *implementations; ++impl) {
            for (size_t i = 0; i < n * n; ++i)
                data[i] = (int32_t)i;
            rotation_job job = {LAB_TAG, n, n, data};
            check_result(implementations[impl](&job, NULL, NULL), LAB_OK, n * n - 1);
            for (size_t row = 0; row < n; ++row)
                for (size_t col = 0; col < n; ++col)
                    assert(data[row * n + col] == (int32_t)((n - 1 - col) * n + row));
        }
    }
    assert(munmap(mapping, 3 * page) == 0);
}

int main(int argc, char **argv)
{
    uint64_t seed = argc == 2 ? strtoull(argv[1], NULL, 10) : 1;
    test_errors();
    puts("OK: empty input, mismatched sizes/tag, null pointers and overflow");
    test_known();
    puts("OK: known clockwise rotation with INT32_MIN/MAX");
    test_random(seed);
    printf("OK: 100000 differential tests, seed=%" PRIu64 "\n", seed);
    check_abi(64);
    check_abi(101);
    puts("OK: ABI and hostile callback (exact and partial progress blocks)");
    test_guard_pages();
    puts("OK: left and right guard pages");
    return 0;
}
