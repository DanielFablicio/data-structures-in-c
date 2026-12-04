#include "framework/unity.h"
#include "custom_asserts.h"
#include "../adts/dynarray_adt.h"
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

// Notes:
//   - The array is generic (elements are elem_size raw bytes). Most tests use
//     int elements through the small helpers below (get_int, push_int, ...),
//     so they read like the non-generic version. The tests in the "Generic
//     elements" section exercise what only exists now: other element sizes,
//     structs, 'out' parameters, at() and alignment.
//   - NULL arguments are not tested: they are not checked with assert(), the
//     sanitizers report them (see the error policy in dynarray.h).
//   - The *_abort tests rely on assert(), so this file must NOT be compiled
//     with -DNDEBUG.
//   - Tests marked "(silent bug)" cover mistakes that ASan alone cannot see,
//     because the memory touched is still inside the allocation.
//   - Tests of one function use, as oracles, only functions tested earlier in
//     this file (fill/push_back, get, set, pop_back, ...).

static dynarray_t *a = NULL;  // an array of int, created in setUp
static dynarray_t *b = NULL;  // free for each test to use

void setUp(void) {
    a = dynarray_new(sizeof(int));
    TEST_ASSERT_NOT_NULL(a);
}

void tearDown(void) {
    dynarray_delete(a);  // delete(NULL) does nothing, by contract
    a = NULL;
    dynarray_delete(b);
    b = NULL;
}

// ---------------------------------------------------------------------------
// Helpers: arrays of int
// ---------------------------------------------------------------------------

static int get_int(const dynarray_t *arr, size_t i) {
    int v;
    dynarray_get(arr, i, &v);
    return v;
}

static void set_int(dynarray_t *arr, size_t i, int v) {
    dynarray_set(arr, i, &v);
}

static bool push_int(dynarray_t *arr, int v) {
    return dynarray_push_back(arr, &v);
}

static int pop_int(dynarray_t *arr) {
    int v;
    dynarray_pop_back(arr, &v);
    return v;
}

static bool insert_int(dynarray_t *arr, size_t i, int v) {
    return dynarray_insert(arr, i, &v);
}

static int remove_int(dynarray_t *arr, size_t i) {
    int v;
    dynarray_remove(arr, i, &v);
    return v;
}

static int front_int(const dynarray_t *arr) {
    int v;
    dynarray_front(arr, &v);
    return v;
}

static int back_int(const dynarray_t *arr) {
    int v;
    dynarray_back(arr, &v);
    return v;
}

static ssize_t find_int(const dynarray_t *arr, int v) {
    return dynarray_find(arr, &v);
}

// Pushes 0, 1, ..., n-1.
static void fill(dynarray_t *arr, size_t n) {
    for (size_t i = 0; i < n; i++)
        TEST_ASSERT_TRUE(push_int(arr, (int)i));
}

// Pushes the listed values, in order (at least one).
#define PUSH_ALL(arr, ...)                                                 \
    do {                                                                   \
        const int vals_[] = {__VA_ARGS__};                                 \
        for (size_t i_ = 0; i_ < sizeof(vals_) / sizeof(vals_[0]); i_++)   \
            TEST_ASSERT_TRUE(push_int((arr), vals_[i_]));                  \
    } while (0)

// Checks that the int array 'arr' holds exactly the listed values, in order
// (at least one).
#define ASSERT_CONTENTS(arr, ...)                                          \
    do {                                                                   \
        const int expected_[] = {__VA_ARGS__};                             \
        const size_t n_ = sizeof(expected_) / sizeof(expected_[0]);        \
        int actual_[sizeof(expected_) / sizeof(expected_[0])];             \
        TEST_ASSERT_EQUAL_size_t(n_, dynarray_len(arr));                   \
        for (size_t i_ = 0; i_ < n_; i_++)                                 \
            actual_[i_] = get_int((arr), i_);                              \
        TEST_ASSERT_EQUAL_INT_ARRAY(expected_, actual_, n_);               \
    } while (0)

// ---------------------------------------------------------------------------
// Helpers: elements of any size (byte patterns) and reference models
// ---------------------------------------------------------------------------

#define MAX_ES 1000        // largest element size used by check_element_size
#define MODEL_MAX_ES 128   // largest element size used by the model tests

// Fills 'dst' (es bytes) with a pattern that depends on 'seed'.
static void make_pattern(unsigned char *dst, size_t es, unsigned seed) {
    for (size_t k = 0; k < es; k++)
        dst[k] = (unsigned char)(seed * 31u + (unsigned)k * 7u + 1u);
}

// Index of the first element of 'model' equal to 'el', or -1.
static ssize_t model_find(const unsigned char *model, size_t mlen, size_t es,
                          const unsigned char *el) {
    for (size_t i = 0; i < mlen; i++) {
        if (memcmp(model + i * es, el, es) == 0)
            return (ssize_t)i;
    }
    return -1;
}

// Checks that 'arr' holds exactly the 'mlen' elements stored in 'model'.
static void check_whole(const dynarray_t *arr, const unsigned char *model,
                        size_t mlen) {
    const size_t es = dynarray_elem_size(arr);
    unsigned char got[MAX_ES];

    TEST_ASSERT_EQUAL_size_t(mlen, dynarray_len(arr));
    for (size_t i = 0; i < mlen; i++) {
        dynarray_get(arr, i, got);
        TEST_ASSERT_EQUAL_MEMORY(model + i * es, got, es);
    }
}

static uint32_t rng_state;

static uint32_t next_rand(void) {  // xorshift32
    uint32_t x = rng_state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    rng_state = x;
    return x;
}

// ---------------------------------------------------------------------------
// new / delete / elem_size
// ---------------------------------------------------------------------------

void test_dynarray_new(void) {
    TEST_ASSERT_EQUAL_size_t(0, dynarray_len(a));
    TEST_ASSERT_GREATER_OR_EQUAL_size_t(dynarray_len(a), dynarray_cap(a));
    TEST_ASSERT_EQUAL_size_t(sizeof(int), dynarray_elem_size(a));
}

void test_dynarray_delete_null_does_nothing(void) {
    dynarray_delete(NULL);
}

void test_dynarray_elem_size(void) {
    b = dynarray_new(24);
    TEST_ASSERT_NOT_NULL(b);
    TEST_ASSERT_EQUAL_size_t(24, dynarray_elem_size(b));

    dynarray_delete(a);
    a = dynarray_with_capacity(1, 10);
    TEST_ASSERT_NOT_NULL(a);
    TEST_ASSERT_EQUAL_size_t(1, dynarray_elem_size(a));
}

void test_dynarray_new_aborts_for_a_zero_element_size(void) {
    TEST_ASSERT_ABORT(dynarray_new(0));
    TEST_ASSERT_ABORT(dynarray_with_capacity(0, 10));
}

// ---------------------------------------------------------------------------
// push_back
// ---------------------------------------------------------------------------

void test_dynarray_push_back(void) {
    TEST_ASSERT_TRUE(push_int(a, 10));
    TEST_ASSERT_TRUE(push_int(a, 20));
    TEST_ASSERT_TRUE(push_int(a, 30));
    ASSERT_CONTENTS(a, 10, 20, 30);
}

void test_dynarray_push_back_copies_the_element(void) {
    int x = 1;
    TEST_ASSERT_TRUE(dynarray_push_back(a, &x));

    x = 2;  // changing the source must not change the array

    TEST_ASSERT_EQUAL_INT(1, get_int(a, 0));
}

void test_dynarray_push_back_grows_past_the_initial_capacity(void) {
    const size_t n = 100;
    fill(a, n);

    TEST_ASSERT_EQUAL_size_t(n, dynarray_len(a));
    TEST_ASSERT_GREATER_OR_EQUAL_size_t(n, dynarray_cap(a));
    for (size_t i = 0; i < n; i++)
        TEST_ASSERT_EQUAL_INT((int)i, get_int(a, i));
}

void test_dynarray_push_back_keeps_len_within_cap(void) {
    for (int i = 0; i < 1000; i++) {
        TEST_ASSERT_TRUE(push_int(a, i));
        TEST_ASSERT_GREATER_OR_EQUAL_size_t(dynarray_len(a), dynarray_cap(a));
    }
}

void test_dynarray_push_back_grows_geometrically(void) {
    // Amortized O(1): the capacity must change only a few times, not on
    // every push.
    size_t changes = 0;
    size_t last_cap = dynarray_cap(a);

    for (int i = 0; i < 10000; i++) {
        TEST_ASSERT_TRUE(push_int(a, i));
        if (dynarray_cap(a) != last_cap) {
            changes++;
            last_cap = dynarray_cap(a);
        }
    }

    TEST_ASSERT_TRUE_MESSAGE(changes < 50, "capacity grows too often");
}

// ---------------------------------------------------------------------------
// pop_back
// ---------------------------------------------------------------------------

void test_dynarray_pop_back(void) {
    fill(a, 3);

    TEST_ASSERT_EQUAL_INT(2, pop_int(a));
    TEST_ASSERT_EQUAL_size_t(2, dynarray_len(a));
    TEST_ASSERT_EQUAL_INT(1, pop_int(a));
    TEST_ASSERT_EQUAL_INT(0, pop_int(a));
    TEST_ASSERT_EQUAL_size_t(0, dynarray_len(a));
}

void test_dynarray_pop_back_then_push_back(void) {
    fill(a, 3);
    pop_int(a);
    TEST_ASSERT_TRUE(push_int(a, 99));
    ASSERT_CONTENTS(a, 0, 1, 99);
}

void test_dynarray_pop_back_with_a_null_out_discards_the_element(void) {
    fill(a, 3);

    dynarray_pop_back(a, NULL);

    ASSERT_CONTENTS(a, 0, 1);
}

void test_dynarray_pop_back_abort(void) {
    TEST_ASSERT_ABORT(pop_int(a));                // empty
    TEST_ASSERT_ABORT(dynarray_pop_back(a, NULL));

    fill(a, 1);
    pop_int(a);                                   // emptied again
    TEST_ASSERT_ABORT(pop_int(a));
}

// ---------------------------------------------------------------------------
// get / set / at
// ---------------------------------------------------------------------------

void test_dynarray_get(void) {
    TEST_ASSERT_TRUE(push_int(a, 7));
    TEST_ASSERT_TRUE(push_int(a, 8));
    TEST_ASSERT_TRUE(push_int(a, 9));

    TEST_ASSERT_EQUAL_INT(7, get_int(a, 0));
    TEST_ASSERT_EQUAL_INT(8, get_int(a, 1));
    TEST_ASSERT_EQUAL_INT(9, get_int(a, 2));
}

void test_dynarray_get_returns_a_copy(void) {
    fill(a, 3);
    int out;
    dynarray_get(a, 1, &out);

    out = 99;  // changing the copy must not change the array

    TEST_ASSERT_EQUAL_INT(1, get_int(a, 1));
}

void test_dynarray_get_abort(void) {
    TEST_ASSERT_ABORT(get_int(a, 0));  // empty

    fill(a, 3);
    // (silent bug) index == len is still inside the allocation: only the
    // assert catches it.
    TEST_ASSERT_ABORT(get_int(a, 3));
    TEST_ASSERT_ABORT(get_int(a, SIZE_MAX));
}

void test_dynarray_set(void) {
    fill(a, 3);

    set_int(a, 0, 100);
    set_int(a, 2, 300);

    ASSERT_CONTENTS(a, 100, 1, 300);
}

void test_dynarray_set_copies_the_element(void) {
    fill(a, 3);
    int x = 5;
    dynarray_set(a, 1, &x);

    x = 6;  // changing the source must not change the array

    TEST_ASSERT_EQUAL_INT(5, get_int(a, 1));
}

void test_dynarray_set_abort(void) {
    TEST_ASSERT_ABORT(set_int(a, 0, 1));  // empty

    fill(a, 3);
    TEST_ASSERT_ABORT(set_int(a, 3, 1));  // (silent bug) index == len
}

void test_dynarray_at_points_into_the_array(void) {
    fill(a, 5);

    int *p = dynarray_at(a, 2);
    *p = 77;

    ASSERT_CONTENTS(a, 0, 1, 77, 3, 4);
}

void test_dynarray_at_elements_are_contiguous(void) {
    fill(a, 5);

    const unsigned char *first = dynarray_at(a, 0);
    for (size_t i = 0; i < 5; i++)
        TEST_ASSERT_TRUE(dynarray_at(a, i) == first + i * sizeof(int));
}

void test_dynarray_at_abort(void) {
    TEST_ASSERT_ABORT(dynarray_at(a, 0));  // empty

    fill(a, 3);
    TEST_ASSERT_ABORT(dynarray_at(a, 3));  // (silent bug) index == len
}

// ---------------------------------------------------------------------------
// reserve
// ---------------------------------------------------------------------------

void test_dynarray_reserve_grows_and_keeps_the_elements(void) {
    fill(a, 5);

    TEST_ASSERT_TRUE(dynarray_reserve(a, 1000));

    TEST_ASSERT_GREATER_OR_EQUAL_size_t(1000, dynarray_cap(a));
    ASSERT_CONTENTS(a, 0, 1, 2, 3, 4);
}

void test_dynarray_reserve_with_enough_capacity_succeeds_and_does_nothing(void) {
    const size_t cap = dynarray_cap(a);

    TEST_ASSERT_TRUE(dynarray_reserve(a, 1));
    TEST_ASSERT_TRUE(dynarray_reserve(a, cap));
    TEST_ASSERT_EQUAL_size_t(cap, dynarray_cap(a));
}

// new_cap * elem_size would overflow: must fail cleanly, before any realloc,
// and leave the array usable. (Assumes elem_size > 1.)
static void check_reserve_overflow(dynarray_t *arr) {
    const size_t cap = dynarray_cap(arr);
    const size_t len = dynarray_len(arr);
    const size_t limit = SIZE_MAX / dynarray_elem_size(arr);

    TEST_ASSERT_FALSE(dynarray_reserve(arr, limit + 1));
    TEST_ASSERT_FALSE(dynarray_reserve(arr, limit + 2));

    TEST_ASSERT_EQUAL_size_t(cap, dynarray_cap(arr));
    TEST_ASSERT_EQUAL_size_t(len, dynarray_len(arr));
}

void test_dynarray_reserve_rejects_size_overflow(void) {
    fill(a, 3);
    check_reserve_overflow(a);
    TEST_ASSERT_TRUE(push_int(a, 3));
    ASSERT_CONTENTS(a, 0, 1, 2, 3);
}

void test_dynarray_reserve_rejects_size_overflow_for_larger_elements(void) {
    b = dynarray_new(1000);
    TEST_ASSERT_NOT_NULL(b);
    check_reserve_overflow(b);
}

// ---------------------------------------------------------------------------
// with_capacity
// ---------------------------------------------------------------------------

void test_dynarray_with_capacity(void) {
    b = dynarray_with_capacity(sizeof(int), 100);

    TEST_ASSERT_NOT_NULL(b);
    TEST_ASSERT_EQUAL_size_t(0, dynarray_len(b));
    TEST_ASSERT_EQUAL_size_t(sizeof(int), dynarray_elem_size(b));
    TEST_ASSERT_GREATER_OR_EQUAL_size_t(100, dynarray_cap(b));
}

void test_dynarray_with_capacity_never_reallocates_up_to_the_capacity(void) {
    b = dynarray_with_capacity(sizeof(int), 100);
    TEST_ASSERT_NOT_NULL(b);
    const size_t cap = dynarray_cap(b);

    fill(b, 100);

    TEST_ASSERT_EQUAL_size_t(cap, dynarray_cap(b));
    for (size_t i = 0; i < 100; i++)
        TEST_ASSERT_EQUAL_INT((int)i, get_int(b, i));
}

void test_dynarray_with_capacity_zero_is_valid(void) {
    // Zero is a valid request, not an allocation failure.
    b = dynarray_with_capacity(sizeof(int), 0);
    TEST_ASSERT_NOT_NULL(b);
    TEST_ASSERT_EQUAL_size_t(0, dynarray_len(b));

    // It must be able to grow from whatever capacity it got.
    fill(b, 40);

    TEST_ASSERT_EQUAL_size_t(40, dynarray_len(b));
    for (size_t i = 0; i < 40; i++)
        TEST_ASSERT_EQUAL_INT((int)i, get_int(b, i));
}

void test_dynarray_with_capacity_grows_from_a_tiny_capacity(void) {
    b = dynarray_with_capacity(sizeof(int), 1);
    TEST_ASSERT_NOT_NULL(b);

    fill(b, 100);

    TEST_ASSERT_EQUAL_size_t(100, dynarray_len(b));
    TEST_ASSERT_GREATER_OR_EQUAL_size_t(100, dynarray_cap(b));
    for (size_t i = 0; i < 100; i++)
        TEST_ASSERT_EQUAL_INT((int)i, get_int(b, i));
}

void test_dynarray_with_capacity_large(void) {
    b = dynarray_with_capacity(sizeof(int), 100000);
    TEST_ASSERT_NOT_NULL(b);
    TEST_ASSERT_EQUAL_size_t(0, dynarray_len(b));
    TEST_ASSERT_GREATER_OR_EQUAL_size_t(100000, dynarray_cap(b));

    PUSH_ALL(b, 1, 2, 3);

    ASSERT_CONTENTS(b, 1, 2, 3);
}

void test_dynarray_with_capacity_rejects_size_overflow(void) {
    // These requests would overflow cap * elem_size. The result must be NULL,
    // not a tiny allocation that claims to be huge. (Assumes elem_size > 1.)
    const size_t limit = SIZE_MAX / sizeof(int);

    TEST_ASSERT_NULL(dynarray_with_capacity(sizeof(int), limit + 1));
    TEST_ASSERT_NULL(dynarray_with_capacity(sizeof(int), limit + 2));
    TEST_ASSERT_NULL(dynarray_with_capacity(1000, SIZE_MAX / 1000 + 1));
    TEST_ASSERT_NULL(dynarray_with_capacity(SIZE_MAX / 2 + 1, 0));
    TEST_ASSERT_NULL(dynarray_with_capacity(SIZE_MAX / 2 + 1, 2));  // huge elements
}

// ---------------------------------------------------------------------------
// insert
// ---------------------------------------------------------------------------

void test_dynarray_insert_in_the_middle(void) {
    fill(a, 3);
    TEST_ASSERT_TRUE(insert_int(a, 1, 99));
    ASSERT_CONTENTS(a, 0, 99, 1, 2);
}

void test_dynarray_insert_at_the_start(void) {
    fill(a, 3);
    TEST_ASSERT_TRUE(insert_int(a, 0, 99));
    ASSERT_CONTENTS(a, 99, 0, 1, 2);
}

void test_dynarray_insert_at_the_end_appends(void) {
    fill(a, 3);
    TEST_ASSERT_TRUE(insert_int(a, 3, 99));
    ASSERT_CONTENTS(a, 0, 1, 2, 99);
}

void test_dynarray_insert_into_an_empty_array(void) {
    TEST_ASSERT_TRUE(insert_int(a, 0, 7));
    ASSERT_CONTENTS(a, 7);
    TEST_ASSERT_TRUE(insert_int(a, 1, 8));
    ASSERT_CONTENTS(a, 7, 8);
}

void test_dynarray_insert_copies_the_element(void) {
    fill(a, 3);
    int x = 50;
    TEST_ASSERT_TRUE(dynarray_insert(a, 1, &x));

    x = 51;  // changing the source must not change the array

    ASSERT_CONTENTS(a, 0, 50, 1, 2);
}

void test_dynarray_insert_into_a_full_array_grows(void) {
    const size_t n = dynarray_cap(a);  // len == cap
    fill(a, n);
    TEST_ASSERT_EQUAL_size_t(dynarray_len(a), dynarray_cap(a));

    const size_t mid = n / 2;
    TEST_ASSERT_TRUE(insert_int(a, mid, 999));

    TEST_ASSERT_EQUAL_size_t(n + 1, dynarray_len(a));
    TEST_ASSERT_GREATER_OR_EQUAL_size_t(n + 1, dynarray_cap(a));
    for (size_t i = 0; i < mid; i++)
        TEST_ASSERT_EQUAL_INT((int)i, get_int(a, i));
    TEST_ASSERT_EQUAL_INT(999, get_int(a, mid));
    for (size_t i = mid; i < n; i++)
        TEST_ASSERT_EQUAL_INT((int)i, get_int(a, i + 1));
}

void test_dynarray_insert_abort(void) {
    TEST_ASSERT_ABORT(insert_int(a, 1, 7));  // empty: only index 0 is valid

    fill(a, 3);
    TEST_ASSERT_ABORT(insert_int(a, 4, 7));  // len + 1
}

// ---------------------------------------------------------------------------
// remove
// ---------------------------------------------------------------------------

void test_dynarray_remove_first_middle_and_last(void) {
    fill(a, 5);

    TEST_ASSERT_EQUAL_INT(0, remove_int(a, 0));
    ASSERT_CONTENTS(a, 1, 2, 3, 4);

    TEST_ASSERT_EQUAL_INT(2, remove_int(a, 1));
    ASSERT_CONTENTS(a, 1, 3, 4);

    TEST_ASSERT_EQUAL_INT(4, remove_int(a, 2));
    ASSERT_CONTENTS(a, 1, 3);
}

void test_dynarray_remove_the_only_element(void) {
    fill(a, 1);
    TEST_ASSERT_EQUAL_INT(0, remove_int(a, 0));
    TEST_ASSERT_EQUAL_size_t(0, dynarray_len(a));
}

void test_dynarray_remove_with_a_null_out_discards_the_element(void) {
    fill(a, 4);

    dynarray_remove(a, 1, NULL);

    ASSERT_CONTENTS(a, 0, 2, 3);
}

void test_dynarray_remove_from_a_full_array(void) {
    // len == cap: moving one element too many reads past the allocation.
    const size_t n = dynarray_cap(a);
    fill(a, n);
    TEST_ASSERT_EQUAL_size_t(dynarray_len(a), dynarray_cap(a));

    TEST_ASSERT_EQUAL_INT(0, remove_int(a, 0));

    TEST_ASSERT_EQUAL_size_t(n - 1, dynarray_len(a));
    TEST_ASSERT_EQUAL_INT(1, get_int(a, 0));
    TEST_ASSERT_EQUAL_INT((int)(n - 1), get_int(a, n - 2));
}

void test_dynarray_remove_abort(void) {
    TEST_ASSERT_ABORT(remove_int(a, 0));  // empty
    TEST_ASSERT_ABORT(dynarray_remove(a, 0, NULL));

    fill(a, 3);
    TEST_ASSERT_ABORT(remove_int(a, 3));  // index == len
}

// ---------------------------------------------------------------------------
// Combinations
// ---------------------------------------------------------------------------

void test_dynarray_insert_then_remove_restores_the_array(void) {
    fill(a, 5);
    TEST_ASSERT_TRUE(insert_int(a, 2, 99));
    TEST_ASSERT_EQUAL_INT(99, remove_int(a, 2));
    ASSERT_CONTENTS(a, 0, 1, 2, 3, 4);
}

void test_dynarray_independent_arrays_do_not_interfere(void) {
    b = dynarray_new(sizeof(int));
    TEST_ASSERT_NOT_NULL(b);

    fill(a, 40);
    TEST_ASSERT_TRUE(push_int(b, 123));
    fill(a, 5);

    ASSERT_CONTENTS(b, 123);
    TEST_ASSERT_EQUAL_size_t(45, dynarray_len(a));
}

// Differential test: applies thousands of pseudo-random operations to 'arr'
// and to a plain C array of bytes (the "model") and compares them after every
// step. Works for any element size up to MODEL_MAX_ES. The seed is fixed, so
// a failure is reproducible.
static void check_against_model(dynarray_t *arr, uint32_t seed, int steps) {
    enum { MAX = 300 };
    static unsigned char model[MAX * MODEL_MAX_ES];
    static unsigned char got[MAX * MODEL_MAX_ES];
    unsigned char el[MODEL_MAX_ES], out[MODEL_MAX_ES];
    const size_t es = dynarray_elem_size(arr);
    size_t mlen = 0;

    TEST_ASSERT_TRUE(es <= MODEL_MAX_ES);
    rng_state = seed;

    for (int step = 0; step < steps; step++) {
        switch (next_rand() % 8) {
        case 0:
        case 1:
        case 2: {  // push_back
            if (mlen == MAX) break;
            make_pattern(el, es, next_rand() % 1000);
            TEST_ASSERT_TRUE(dynarray_push_back(arr, el));
            memcpy(model + mlen * es, el, es);
            mlen++;
            break;
        }
        case 3:
        case 4: {  // insert at a random position (0..len)
            if (mlen == MAX) break;
            const size_t i = next_rand() % (mlen + 1);
            make_pattern(el, es, next_rand() % 1000);
            TEST_ASSERT_TRUE(dynarray_insert(arr, i, el));
            memmove(model + (i + 1) * es, model + i * es, (mlen - i) * es);
            memcpy(model + i * es, el, es);
            mlen++;
            break;
        }
        case 5: {  // remove at a random position
            if (mlen == 0) break;
            const size_t i = next_rand() % mlen;
            dynarray_remove(arr, i, out);
            TEST_ASSERT_EQUAL_MEMORY(model + i * es, out, es);
            memmove(model + i * es, model + (i + 1) * es, (mlen - i - 1) * es);
            mlen--;
            break;
        }
        case 6: {  // pop_back
            if (mlen == 0) break;
            dynarray_pop_back(arr, out);
            TEST_ASSERT_EQUAL_MEMORY(model + (mlen - 1) * es, out, es);
            mlen--;
            break;
        }
        default: {  // set
            if (mlen == 0) break;
            const size_t i = next_rand() % mlen;
            make_pattern(el, es, next_rand() % 1000);
            dynarray_set(arr, i, el);
            memcpy(model + i * es, el, es);
            break;
        }
        }

        TEST_ASSERT_EQUAL_size_t(mlen, dynarray_len(arr));
        TEST_ASSERT_GREATER_OR_EQUAL_size_t(mlen, dynarray_cap(arr));
        for (size_t i = 0; i < mlen; i++)
            dynarray_get(arr, i, got + i * es);
        if (mlen > 0)
            TEST_ASSERT_EQUAL_MEMORY_MESSAGE(model, got, mlen * es,
                                             "content diverged from the model");
    }
}

void test_dynarray_matches_a_reference_model(void) {
    check_against_model(a, 2463534242u, 5000);
}

void test_dynarray_matches_a_reference_model_for_other_element_sizes(void) {
    const size_t sizes[] = {1, 2, 3, 8, 24, 100};

    for (size_t i = 0; i < sizeof(sizes) / sizeof(sizes[0]); i++) {
        dynarray_delete(a);
        a = dynarray_new(sizes[i]);
        TEST_ASSERT_NOT_NULL(a);
        check_against_model(a, 777u + (uint32_t)i, 3000);
    }
}

// Runs the differential test from several starting capacities, tiny ones
// included, so growth, insert and remove at len == cap happen at many
// different moments. (The sequence of operations is the same every time.)
void test_dynarray_with_capacity_matches_a_reference_model(void) {
    const size_t caps[] = {0, 1, 2, 3, 7, 16, 100};

    for (size_t i = 0; i < sizeof(caps) / sizeof(caps[0]); i++) {
        dynarray_delete(a);
        a = dynarray_with_capacity(sizeof(int), caps[i]);
        TEST_ASSERT_NOT_NULL(a);
        check_against_model(a, 2463534242u, 5000);
    }
}

// ---------------------------------------------------------------------------
// empty / clear
// ---------------------------------------------------------------------------

void test_dynarray_empty(void) {
    TEST_ASSERT_TRUE(dynarray_empty(a));

    TEST_ASSERT_TRUE(push_int(a, 1));
    TEST_ASSERT_FALSE(dynarray_empty(a));

    pop_int(a);
    TEST_ASSERT_TRUE(dynarray_empty(a));
}

void test_dynarray_clear(void) {
    fill(a, 5);

    dynarray_clear(a);

    TEST_ASSERT_EQUAL_size_t(0, dynarray_len(a));
    TEST_ASSERT_TRUE(dynarray_empty(a));
}

void test_dynarray_clear_keeps_the_capacity(void) {
    fill(a, 100);
    const size_t cap = dynarray_cap(a);

    dynarray_clear(a);

    TEST_ASSERT_EQUAL_size_t(cap, dynarray_cap(a));
}

void test_dynarray_clear_on_an_empty_array_does_nothing(void) {
    const size_t cap = dynarray_cap(a);

    dynarray_clear(a);

    TEST_ASSERT_EQUAL_size_t(0, dynarray_len(a));
    TEST_ASSERT_EQUAL_size_t(cap, dynarray_cap(a));
}

void test_dynarray_can_be_reused_after_clear(void) {
    fill(a, 20);
    dynarray_clear(a);

    PUSH_ALL(a, 7, 8);

    ASSERT_CONTENTS(a, 7, 8);
    TEST_ASSERT_ABORT(get_int(a, 2));  // (silent bug) old elements: out
}

// ---------------------------------------------------------------------------
// front / back
// ---------------------------------------------------------------------------

void test_dynarray_front_and_back(void) {
    fill(a, 5);

    TEST_ASSERT_EQUAL_INT(0, front_int(a));
    TEST_ASSERT_EQUAL_INT(4, back_int(a));
}

void test_dynarray_front_and_back_of_a_single_element(void) {
    TEST_ASSERT_TRUE(push_int(a, 42));

    TEST_ASSERT_EQUAL_INT(42, front_int(a));
    TEST_ASSERT_EQUAL_INT(42, back_int(a));
}

void test_dynarray_front_and_back_follow_the_changes(void) {
    fill(a, 3);                                  // 0 1 2

    TEST_ASSERT_TRUE(insert_int(a, 0, 90));      // 90 0 1 2
    TEST_ASSERT_EQUAL_INT(90, front_int(a));

    TEST_ASSERT_TRUE(push_int(a, 91));           // 90 0 1 2 91
    TEST_ASSERT_EQUAL_INT(91, back_int(a));

    pop_int(a);                                  // 90 0 1 2
    TEST_ASSERT_EQUAL_INT(2, back_int(a));

    remove_int(a, 0);                            // 0 1 2
    TEST_ASSERT_EQUAL_INT(0, front_int(a));
}

void test_dynarray_front_and_back_abort(void) {
    TEST_ASSERT_ABORT(front_int(a));
    TEST_ASSERT_ABORT(back_int(a));

    // (silent bug) the old elements are still in memory after clear().
    fill(a, 3);
    dynarray_clear(a);
    TEST_ASSERT_ABORT(front_int(a));
    TEST_ASSERT_ABORT(back_int(a));
}

// ---------------------------------------------------------------------------
// find
// ---------------------------------------------------------------------------

void test_dynarray_find(void) {
    PUSH_ALL(a, 5, 3, 8, 3, 1);

    TEST_ASSERT_EQUAL_INT64(0, find_int(a, 5));
    TEST_ASSERT_EQUAL_INT64(2, find_int(a, 8));
    TEST_ASSERT_EQUAL_INT64(4, find_int(a, 1));
}

void test_dynarray_find_returns_the_first_occurrence(void) {
    PUSH_ALL(a, 5, 3, 8, 3, 1);

    TEST_ASSERT_EQUAL_INT64(1, find_int(a, 3));
}

void test_dynarray_find_missing_value(void) {
    TEST_ASSERT_EQUAL_INT64(-1, find_int(a, 1));  // empty

    PUSH_ALL(a, 5, 3, 8);
    TEST_ASSERT_EQUAL_INT64(-1, find_int(a, 99));
}

void test_dynarray_find_in_a_grown_array(void) {
    fill(a, 100);

    TEST_ASSERT_EQUAL_INT64(0, find_int(a, 0));
    TEST_ASSERT_EQUAL_INT64(57, find_int(a, 57));
    TEST_ASSERT_EQUAL_INT64(99, find_int(a, 99));
    TEST_ASSERT_EQUAL_INT64(-1, find_int(a, 100));
}

void test_dynarray_find_ignores_removed_elements(void) {
    // (silent bug) removed values may still be in memory past len.
    PUSH_ALL(a, 10, 20, 30);
    pop_int(a);
    TEST_ASSERT_EQUAL_INT64(-1, find_int(a, 30));

    dynarray_clear(a);
    TEST_ASSERT_EQUAL_INT64(-1, find_int(a, 10));
}

// ---------------------------------------------------------------------------
// clone
// ---------------------------------------------------------------------------

void test_dynarray_clone_has_the_same_elements(void) {
    fill(a, 5);

    b = dynarray_clone(a);

    TEST_ASSERT_NOT_NULL(b);
    TEST_ASSERT_TRUE(b != a);
    TEST_ASSERT_EQUAL_size_t(sizeof(int), dynarray_elem_size(b));
    ASSERT_CONTENTS(b, 0, 1, 2, 3, 4);
    ASSERT_CONTENTS(a, 0, 1, 2, 3, 4);  // the original is untouched
}

void test_dynarray_clone_is_independent_of_the_original(void) {
    fill(a, 5);
    b = dynarray_clone(a);
    TEST_ASSERT_NOT_NULL(b);

    set_int(a, 0, 100);
    TEST_ASSERT_TRUE(push_int(a, 5));
    pop_int(b);
    set_int(b, 1, 200);

    ASSERT_CONTENTS(a, 100, 1, 2, 3, 4, 5);
    ASSERT_CONTENTS(b, 0, 200, 2, 3);
}

void test_dynarray_clone_of_an_empty_array(void) {
    b = dynarray_clone(a);
    TEST_ASSERT_NOT_NULL(b);
    TEST_ASSERT_EQUAL_size_t(0, dynarray_len(b));

    // The clone must be able to grow from whatever capacity it got.
    fill(b, 50);

    TEST_ASSERT_EQUAL_size_t(50, dynarray_len(b));
    TEST_ASSERT_EQUAL_size_t(0, dynarray_len(a));
}

void test_dynarray_clone_of_a_large_array(void) {
    const size_t n = 1000;
    fill(a, n);

    b = dynarray_clone(a);

    TEST_ASSERT_NOT_NULL(b);
    TEST_ASSERT_EQUAL_size_t(n, dynarray_len(b));
    TEST_ASSERT_GREATER_OR_EQUAL_size_t(n, dynarray_cap(b));
    for (size_t i = 0; i < n; i++)
        TEST_ASSERT_EQUAL_INT((int)i, get_int(b, i));

    // Both keep growing without interfering with each other.
    TEST_ASSERT_TRUE(push_int(a, -1));
    TEST_ASSERT_TRUE(push_int(b, -2));
    TEST_ASSERT_EQUAL_INT(-1, get_int(a, n));
    TEST_ASSERT_EQUAL_INT(-2, get_int(b, n));
}

void test_dynarray_clone_survives_deleting_the_original(void) {
    fill(a, 30);
    b = dynarray_clone(a);
    TEST_ASSERT_NOT_NULL(b);

    dynarray_delete(a);  // a clone sharing the buffer would break here
    a = NULL;

    for (size_t i = 0; i < 30; i++)
        TEST_ASSERT_EQUAL_INT((int)i, get_int(b, i));
}

// ---------------------------------------------------------------------------
// equals
// ---------------------------------------------------------------------------

void test_dynarray_equals(void) {
    PUSH_ALL(a, 1, 2, 3);
    b = dynarray_new(sizeof(int));
    TEST_ASSERT_NOT_NULL(b);
    PUSH_ALL(b, 1, 2, 3);

    TEST_ASSERT_TRUE(dynarray_equals(a, b));
    TEST_ASSERT_TRUE(dynarray_equals(b, a));
    TEST_ASSERT_TRUE(dynarray_equals(a, a));
}

void test_dynarray_equals_two_empty_arrays(void) {
    b = dynarray_new(sizeof(int));
    TEST_ASSERT_NOT_NULL(b);

    TEST_ASSERT_TRUE(dynarray_equals(a, b));
}

void test_dynarray_equals_with_different_lengths(void) {
    PUSH_ALL(a, 1, 2, 3);
    b = dynarray_new(sizeof(int));
    TEST_ASSERT_NOT_NULL(b);
    PUSH_ALL(b, 1, 2, 3, 4);

    TEST_ASSERT_FALSE(dynarray_equals(a, b));
    TEST_ASSERT_FALSE(dynarray_equals(b, a));

    dynarray_clear(a);
    TEST_ASSERT_FALSE(dynarray_equals(a, b));  // empty vs non-empty
    TEST_ASSERT_FALSE(dynarray_equals(b, a));
}

void test_dynarray_equals_with_different_elements(void) {
    PUSH_ALL(a, 1, 2, 3);
    b = dynarray_new(sizeof(int));
    TEST_ASSERT_NOT_NULL(b);
    PUSH_ALL(b, 9, 2, 3);                      // first differs
    TEST_ASSERT_FALSE(dynarray_equals(a, b));
    TEST_ASSERT_FALSE(dynarray_equals(b, a));

    set_int(b, 0, 1);
    set_int(b, 1, 9);                          // middle differs
    TEST_ASSERT_FALSE(dynarray_equals(a, b));

    set_int(b, 1, 2);
    set_int(b, 2, 9);                          // last differs
    TEST_ASSERT_FALSE(dynarray_equals(a, b));

    set_int(b, 2, 3);                          // now equal again
    TEST_ASSERT_TRUE(dynarray_equals(a, b));
}

void test_dynarray_equals_ignores_the_capacity(void) {
    PUSH_ALL(a, 1, 2, 3);
    b = dynarray_new(sizeof(int));
    TEST_ASSERT_NOT_NULL(b);
    PUSH_ALL(b, 1, 2, 3);
    TEST_ASSERT_TRUE(dynarray_reserve(b, 1000));

    TEST_ASSERT_TRUE(dynarray_equals(a, b));
}

void test_dynarray_equals_ignores_removed_elements(void) {
    // (silent bug) the 4 stays in memory past len after pop_back().
    PUSH_ALL(a, 1, 2, 3, 4);
    pop_int(a);
    b = dynarray_new(sizeof(int));
    TEST_ASSERT_NOT_NULL(b);
    PUSH_ALL(b, 1, 2, 3);

    TEST_ASSERT_TRUE(dynarray_equals(a, b));
}

void test_dynarray_equals_aborts_for_different_element_sizes(void) {
    b = dynarray_new(1);
    TEST_ASSERT_NOT_NULL(b);

    TEST_ASSERT_ABORT(dynarray_equals(a, b));
}

// Differential test for empty/front/back/find/clone/equals, for any element
// size up to MODEL_MAX_ES. The patterns come from a small set of seeds
// (0..49), so duplicates and hits are common. Uses 'b' for the clones.
static void check_queries_against_model(dynarray_t *arr, uint32_t seed, int steps) {
    enum { MAX = 300 };
    static unsigned char model[MAX * MODEL_MAX_ES];
    unsigned char el[MODEL_MAX_ES], probe[MODEL_MAX_ES], out[MODEL_MAX_ES];
    const size_t es = dynarray_elem_size(arr);
    size_t mlen = 0;

    TEST_ASSERT_TRUE(es <= MODEL_MAX_ES);
    rng_state = seed;

    for (int step = 0; step < steps; step++) {
        switch (next_rand() % 6) {
        case 0:
        case 1: {  // push_back
            if (mlen == MAX) break;
            make_pattern(el, es, next_rand() % 50);
            TEST_ASSERT_TRUE(dynarray_push_back(arr, el));
            memcpy(model + mlen * es, el, es);
            mlen++;
            break;
        }
        case 2: {  // insert
            if (mlen == MAX) break;
            const size_t i = next_rand() % (mlen + 1);
            make_pattern(el, es, next_rand() % 50);
            TEST_ASSERT_TRUE(dynarray_insert(arr, i, el));
            memmove(model + (i + 1) * es, model + i * es, (mlen - i) * es);
            memcpy(model + i * es, el, es);
            mlen++;
            break;
        }
        case 3: {  // remove
            if (mlen == 0) break;
            const size_t i = next_rand() % mlen;
            dynarray_remove(arr, i, NULL);
            memmove(model + i * es, model + (i + 1) * es, (mlen - i - 1) * es);
            mlen--;
            break;
        }
        case 4: {  // pop_back
            if (mlen == 0) break;
            dynarray_pop_back(arr, NULL);
            mlen--;
            break;
        }
        default: {  // clear, now and then
            if (next_rand() % 25 == 0) {
                dynarray_clear(arr);
                mlen = 0;
            }
            break;
        }
        }

        TEST_ASSERT_EQUAL_INT(mlen == 0 ? 1 : 0, dynarray_empty(arr) ? 1 : 0);
        if (mlen > 0) {
            dynarray_front(arr, out);
            TEST_ASSERT_EQUAL_MEMORY(model, out, es);
            dynarray_back(arr, out);
            TEST_ASSERT_EQUAL_MEMORY(model + (mlen - 1) * es, out, es);
        }

        make_pattern(probe, es, next_rand() % 50);
        TEST_ASSERT_EQUAL_INT64(model_find(model, mlen, es, probe),
                                dynarray_find(arr, probe));

        if (step % 100 == 0) {
            dynarray_delete(b);  // NULL on the first pass: does nothing
            b = dynarray_clone(arr);
            TEST_ASSERT_NOT_NULL(b);
            TEST_ASSERT_TRUE(dynarray_equals(arr, b));
            TEST_ASSERT_TRUE(dynarray_equals(b, arr));
            if (mlen > 0) {  // changing one byte must make them differ
                const size_t i = mlen / 2;
                dynarray_get(b, i, el);
                el[0] ^= 0xFF;
                dynarray_set(b, i, el);
                TEST_ASSERT_FALSE(dynarray_equals(arr, b));
            }
        }
    }
}

void test_dynarray_queries_match_a_reference_model(void) {
    check_queries_against_model(a, 88172645u, 2000);
}

void test_dynarray_queries_match_a_reference_model_for_other_element_sizes(void) {
    const size_t sizes[] = {1, 3, 24};

    for (size_t i = 0; i < sizeof(sizes) / sizeof(sizes[0]); i++) {
        dynarray_delete(a);
        a = dynarray_new(sizes[i]);
        TEST_ASSERT_NOT_NULL(a);
        check_queries_against_model(a, 88172645u + (uint32_t)i, 2000);
    }
}

// ---------------------------------------------------------------------------
// Generic elements: other sizes, structs, 'out' parameters, alignment
// ---------------------------------------------------------------------------

// Exercises every operation on an array of 'es'-byte elements, checking each
// step against a plain C array of bytes. Uses 'b' for the array and 'a' for
// the clone.
static unsigned char g_model[200 * MAX_ES];

static void check_element_size(size_t es) {
    unsigned char el[MAX_ES], out[MAX_ES];
    size_t mlen = 0;

    b = dynarray_new(es);
    TEST_ASSERT_NOT_NULL(b);
    TEST_ASSERT_EQUAL_size_t(es, dynarray_elem_size(b));

    // push_back
    for (unsigned s = 0; s < 100; s++) {
        make_pattern(el, es, s);
        TEST_ASSERT_TRUE(dynarray_push_back(b, el));
        memcpy(g_model + mlen * es, el, es);
        mlen++;
    }
    TEST_ASSERT_GREATER_OR_EQUAL_size_t(mlen, dynarray_cap(b));
    check_whole(b, g_model, mlen);

    // The elements are contiguous, es bytes apart.
    const unsigned char *first = dynarray_at(b, 0);
    for (size_t i = 0; i < mlen; i++)
        TEST_ASSERT_TRUE(dynarray_at(b, i) == first + i * es);

    // set, and writing in place through at()
    make_pattern(el, es, 7);
    dynarray_set(b, 3, el);
    memcpy(g_model + 3 * es, el, es);
    memset(dynarray_at(b, 4), 0x5A, es);
    memset(g_model + 4 * es, 0x5A, es);
    check_whole(b, g_model, mlen);

    // insert in the middle, at the start and at the end
    make_pattern(el, es, 200);
    TEST_ASSERT_TRUE(dynarray_insert(b, 50, el));
    memmove(g_model + 51 * es, g_model + 50 * es, (mlen - 50) * es);
    memcpy(g_model + 50 * es, el, es);
    mlen++;

    make_pattern(el, es, 201);
    TEST_ASSERT_TRUE(dynarray_insert(b, 0, el));
    memmove(g_model + es, g_model, mlen * es);
    memcpy(g_model, el, es);
    mlen++;

    make_pattern(el, es, 202);
    TEST_ASSERT_TRUE(dynarray_insert(b, mlen, el));
    memcpy(g_model + mlen * es, el, es);
    mlen++;
    check_whole(b, g_model, mlen);

    // remove the first, a middle and the last element
    dynarray_remove(b, 0, out);
    TEST_ASSERT_EQUAL_MEMORY(g_model, out, es);
    memmove(g_model, g_model + es, (mlen - 1) * es);
    mlen--;

    dynarray_remove(b, 20, out);
    TEST_ASSERT_EQUAL_MEMORY(g_model + 20 * es, out, es);
    memmove(g_model + 20 * es, g_model + 21 * es, (mlen - 21) * es);
    mlen--;

    dynarray_remove(b, mlen - 1, out);
    TEST_ASSERT_EQUAL_MEMORY(g_model + (mlen - 1) * es, out, es);
    mlen--;
    check_whole(b, g_model, mlen);

    // front, back, pop_back
    dynarray_front(b, out);
    TEST_ASSERT_EQUAL_MEMORY(g_model, out, es);
    dynarray_back(b, out);
    TEST_ASSERT_EQUAL_MEMORY(g_model + (mlen - 1) * es, out, es);
    dynarray_pop_back(b, out);
    TEST_ASSERT_EQUAL_MEMORY(g_model + (mlen - 1) * es, out, es);
    mlen--;
    check_whole(b, g_model, mlen);

    // find: every element must be found at its first occurrence
    for (size_t i = 0; i < mlen; i++)
        TEST_ASSERT_EQUAL_INT64(model_find(g_model, mlen, es, g_model + i * es),
                                dynarray_find(b, g_model + i * es));

    // clone and equals
    dynarray_delete(a);
    a = dynarray_clone(b);
    TEST_ASSERT_NOT_NULL(a);
    TEST_ASSERT_EQUAL_size_t(es, dynarray_elem_size(a));
    check_whole(a, g_model, mlen);
    TEST_ASSERT_TRUE(dynarray_equals(a, b));

    dynarray_back(a, el);
    el[es - 1] ^= 0xFF;  // differs in the last byte of the last element
    dynarray_set(a, mlen - 1, el);
    TEST_ASSERT_FALSE(dynarray_equals(a, b));

    // clear
    dynarray_clear(b);
    TEST_ASSERT_EQUAL_size_t(0, dynarray_len(b));
    TEST_ASSERT_EQUAL_INT64(-1, dynarray_find(b, g_model));
}

void test_dynarray_elements_of_1_byte(void)    { check_element_size(1); }
void test_dynarray_elements_of_3_bytes(void)   { check_element_size(3); }  // odd size
void test_dynarray_elements_of_8_bytes(void)   { check_element_size(8); }
void test_dynarray_elements_of_24_bytes(void)  { check_element_size(24); }
void test_dynarray_elements_of_100_bytes(void) { check_element_size(100); }
void test_dynarray_elements_of_1000_bytes(void) { check_element_size(1000); }

// Writes into a larger buffer with canary bytes after the element: the 'out'
// parameters must write exactly elem_size bytes, no more.
static void check_out(const unsigned char *out, size_t total, int expected) {
    int v;
    memcpy(&v, out, sizeof(int));
    TEST_ASSERT_EQUAL_INT(expected, v);
    for (size_t k = sizeof(int); k < total; k++)
        TEST_ASSERT_EQUAL_HEX8(0xAA, out[k]);
}

void test_dynarray_out_parameters_write_exactly_elem_size_bytes(void) {
    unsigned char out[16];
    fill(a, 3);  // 0 1 2

    memset(out, 0xAA, sizeof out);
    dynarray_get(a, 1, out);
    check_out(out, sizeof out, 1);

    memset(out, 0xAA, sizeof out);
    dynarray_front(a, out);
    check_out(out, sizeof out, 0);

    memset(out, 0xAA, sizeof out);
    dynarray_back(a, out);
    check_out(out, sizeof out, 2);

    memset(out, 0xAA, sizeof out);
    dynarray_remove(a, 0, out);  // 1 2
    check_out(out, sizeof out, 0);

    memset(out, 0xAA, sizeof out);
    dynarray_pop_back(a, out);   // 1
    check_out(out, sizeof out, 2);
}

struct mixed {
    char tag;
    double value;
    short id;
};

void test_dynarray_at_is_aligned_for_the_element_type(void) {
    b = dynarray_new(sizeof(struct mixed));
    TEST_ASSERT_NOT_NULL(b);

    struct mixed m;
    memset(&m, 0, sizeof m);
    for (int i = 0; i < 50; i++) {
        m.tag = (char)i;
        m.value = i * 0.5;
        m.id = (short)(i * 3);
        TEST_ASSERT_TRUE(dynarray_push_back(b, &m));
    }

    for (size_t i = 0; i < 50; i++) {
        const struct mixed *p = dynarray_at(b, i);
        TEST_ASSERT_EQUAL_size_t(0, (uintptr_t)p % _Alignof(struct mixed));
        TEST_ASSERT_EQUAL_INT((int)i, p->tag);
        TEST_ASSERT_TRUE(p->value == (double)i * 0.5);
        TEST_ASSERT_EQUAL_INT((int)(i * 3), p->id);
    }
}

struct record {
    char name[10];
    int id;
    double score;
};

static struct record make_record(int i) {
    struct record r;
    memset(&r, 0, sizeof r);  // zero the padding too: find() compares bytes
    snprintf(r.name, sizeof r.name, "item%d", i);
    r.id = i;
    r.score = i * 1.5;
    return r;
}

void test_dynarray_stores_structs(void) {
    b = dynarray_new(sizeof(struct record));
    TEST_ASSERT_NOT_NULL(b);

    for (int i = 0; i < 40; i++) {
        struct record r = make_record(i);
        TEST_ASSERT_TRUE(dynarray_push_back(b, &r));
    }

    // get copies the struct out
    struct record got;
    dynarray_get(b, 7, &got);
    TEST_ASSERT_EQUAL_STRING("item7", got.name);
    TEST_ASSERT_EQUAL_INT(7, got.id);
    TEST_ASSERT_TRUE(got.score == 10.5);

    // at() edits in place; the earlier copy is not affected
    struct record *p = dynarray_at(b, 7);
    p->id = 700;
    TEST_ASSERT_EQUAL_INT(7, got.id);
    dynarray_get(b, 7, &got);
    TEST_ASSERT_EQUAL_INT(700, got.id);

    // find compares the bytes of the whole struct
    struct record wanted = make_record(9);
    TEST_ASSERT_EQUAL_INT64(9, dynarray_find(b, &wanted));
    wanted.score += 1.0;
    TEST_ASSERT_EQUAL_INT64(-1, dynarray_find(b, &wanted));

    // insert and remove move whole structs
    struct record extra = make_record(100);
    TEST_ASSERT_TRUE(dynarray_insert(b, 0, &extra));
    TEST_ASSERT_EQUAL_size_t(41, dynarray_len(b));
    dynarray_remove(b, 1, &got);
    TEST_ASSERT_EQUAL_STRING("item0", got.name);
    dynarray_front(b, &got);
    TEST_ASSERT_EQUAL_STRING("item100", got.name);
    TEST_ASSERT_EQUAL_INT(100, got.id);
    dynarray_back(b, &got);
    TEST_ASSERT_EQUAL_STRING("item39", got.name);
}

// ---------------------------------------------------------------------------

int main(void) {
    UNITY_BEGIN();

    RUN_TEST(test_dynarray_new);
    RUN_TEST(test_dynarray_delete_null_does_nothing);
    RUN_TEST(test_dynarray_elem_size);
    RUN_TEST(test_dynarray_new_aborts_for_a_zero_element_size);

    RUN_TEST(test_dynarray_push_back);
    RUN_TEST(test_dynarray_push_back_copies_the_element);
    RUN_TEST(test_dynarray_push_back_grows_past_the_initial_capacity);
    RUN_TEST(test_dynarray_push_back_keeps_len_within_cap);
    RUN_TEST(test_dynarray_push_back_grows_geometrically);

    RUN_TEST(test_dynarray_pop_back);
    RUN_TEST(test_dynarray_pop_back_then_push_back);
    RUN_TEST(test_dynarray_pop_back_with_a_null_out_discards_the_element);
    RUN_TEST(test_dynarray_pop_back_abort);

    RUN_TEST(test_dynarray_get);
    RUN_TEST(test_dynarray_get_returns_a_copy);
    RUN_TEST(test_dynarray_get_abort);
    RUN_TEST(test_dynarray_set);
    RUN_TEST(test_dynarray_set_copies_the_element);
    RUN_TEST(test_dynarray_set_abort);
    RUN_TEST(test_dynarray_at_points_into_the_array);
    RUN_TEST(test_dynarray_at_elements_are_contiguous);
    RUN_TEST(test_dynarray_at_abort);

    RUN_TEST(test_dynarray_reserve_grows_and_keeps_the_elements);
    RUN_TEST(test_dynarray_reserve_with_enough_capacity_succeeds_and_does_nothing);
    RUN_TEST(test_dynarray_reserve_rejects_size_overflow);
    RUN_TEST(test_dynarray_reserve_rejects_size_overflow_for_larger_elements);

    RUN_TEST(test_dynarray_with_capacity);
    RUN_TEST(test_dynarray_with_capacity_never_reallocates_up_to_the_capacity);
    RUN_TEST(test_dynarray_with_capacity_zero_is_valid);
    RUN_TEST(test_dynarray_with_capacity_grows_from_a_tiny_capacity);
    RUN_TEST(test_dynarray_with_capacity_large);
    RUN_TEST(test_dynarray_with_capacity_rejects_size_overflow);

    RUN_TEST(test_dynarray_insert_in_the_middle);
    RUN_TEST(test_dynarray_insert_at_the_start);
    RUN_TEST(test_dynarray_insert_at_the_end_appends);
    RUN_TEST(test_dynarray_insert_into_an_empty_array);
    RUN_TEST(test_dynarray_insert_copies_the_element);
    RUN_TEST(test_dynarray_insert_into_a_full_array_grows);
    RUN_TEST(test_dynarray_insert_abort);

    RUN_TEST(test_dynarray_remove_first_middle_and_last);
    RUN_TEST(test_dynarray_remove_the_only_element);
    RUN_TEST(test_dynarray_remove_with_a_null_out_discards_the_element);
    RUN_TEST(test_dynarray_remove_from_a_full_array);
    RUN_TEST(test_dynarray_remove_abort);

    RUN_TEST(test_dynarray_insert_then_remove_restores_the_array);
    RUN_TEST(test_dynarray_independent_arrays_do_not_interfere);
    RUN_TEST(test_dynarray_matches_a_reference_model);
    RUN_TEST(test_dynarray_matches_a_reference_model_for_other_element_sizes);
    RUN_TEST(test_dynarray_with_capacity_matches_a_reference_model);

    RUN_TEST(test_dynarray_empty);
    RUN_TEST(test_dynarray_clear);
    RUN_TEST(test_dynarray_clear_keeps_the_capacity);
    RUN_TEST(test_dynarray_clear_on_an_empty_array_does_nothing);
    RUN_TEST(test_dynarray_can_be_reused_after_clear);

    RUN_TEST(test_dynarray_front_and_back);
    RUN_TEST(test_dynarray_front_and_back_of_a_single_element);
    RUN_TEST(test_dynarray_front_and_back_follow_the_changes);
    RUN_TEST(test_dynarray_front_and_back_abort);

    RUN_TEST(test_dynarray_find);
    RUN_TEST(test_dynarray_find_returns_the_first_occurrence);
    RUN_TEST(test_dynarray_find_missing_value);
    RUN_TEST(test_dynarray_find_in_a_grown_array);
    RUN_TEST(test_dynarray_find_ignores_removed_elements);

    RUN_TEST(test_dynarray_clone_has_the_same_elements);
    RUN_TEST(test_dynarray_clone_is_independent_of_the_original);
    RUN_TEST(test_dynarray_clone_of_an_empty_array);
    RUN_TEST(test_dynarray_clone_of_a_large_array);
    RUN_TEST(test_dynarray_clone_survives_deleting_the_original);

    RUN_TEST(test_dynarray_equals);
    RUN_TEST(test_dynarray_equals_two_empty_arrays);
    RUN_TEST(test_dynarray_equals_with_different_lengths);
    RUN_TEST(test_dynarray_equals_with_different_elements);
    RUN_TEST(test_dynarray_equals_ignores_the_capacity);
    RUN_TEST(test_dynarray_equals_ignores_removed_elements);
    RUN_TEST(test_dynarray_equals_aborts_for_different_element_sizes);
    RUN_TEST(test_dynarray_queries_match_a_reference_model);
    RUN_TEST(test_dynarray_queries_match_a_reference_model_for_other_element_sizes);

    RUN_TEST(test_dynarray_elements_of_1_byte);
    RUN_TEST(test_dynarray_elements_of_3_bytes);
    RUN_TEST(test_dynarray_elements_of_8_bytes);
    RUN_TEST(test_dynarray_elements_of_24_bytes);
    RUN_TEST(test_dynarray_elements_of_100_bytes);
    RUN_TEST(test_dynarray_elements_of_1000_bytes);
    RUN_TEST(test_dynarray_out_parameters_write_exactly_elem_size_bytes);
    RUN_TEST(test_dynarray_at_is_aligned_for_the_element_type);
    RUN_TEST(test_dynarray_stores_structs);

    return UNITY_END();
}
