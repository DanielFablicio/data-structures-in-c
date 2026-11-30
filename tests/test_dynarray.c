#include "framework/unity.h"
#include "custom_asserts.h"
#include "../adts/dynarray.h"
#include <stddef.h>
#include <stdint.h>
#include <string.h>

// Notes:
//   - These tests assume dynarray_elem_t is int (see ASSERT_CONTENTS and
//     PUSH_ALL). When the element type changes, adapt the helpers.
//   - NULL arguments are not tested: they are not checked with assert(), the
//     sanitizers report them (see the error policy in dynarray.h).
//   - The *_abort tests rely on assert(), so this file must NOT be compiled
//     with -DNDEBUG.
//   - Tests marked "(silent bug)" cover mistakes that ASan alone cannot see,
//     because the memory touched is still inside the allocation.
//   - Tests of one function use, as oracles, only functions tested earlier in
//     this file (fill/push_back, get, set, pop_back, ...).

static dynarray_t *a = NULL;
static dynarray_t *b = NULL;

void setUp(void) {
    a = dynarray_new();
    TEST_ASSERT_NOT_NULL(a);
}

void tearDown(void) {
    dynarray_delete(a);  // delete(NULL) does nothing, by contract
    a = NULL;
    dynarray_delete(b);
    b = NULL;
}

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

// Pushes 0, 1, ..., n-1.
static void fill(dynarray_t *arr, size_t n) {
    for (size_t i = 0; i < n; i++)
        TEST_ASSERT_TRUE(dynarray_push_back(arr, (dynarray_elem_t)i));
}

// Pushes the listed values, in order (at least one).
#define PUSH_ALL(arr, ...)                                                 \
    do {                                                                   \
        const int vals_[] = {__VA_ARGS__};                                 \
        for (size_t i_ = 0; i_ < sizeof(vals_) / sizeof(vals_[0]); i_++)   \
            TEST_ASSERT_TRUE(dynarray_push_back((arr), vals_[i_]));        \
    } while (0)

// Checks that 'arr' holds exactly the listed values, in order (at least one).
#define ASSERT_CONTENTS(arr, ...)                                          \
    do {                                                                   \
        const int expected_[] = {__VA_ARGS__};                             \
        const size_t n_ = sizeof(expected_) / sizeof(expected_[0]);        \
        int actual_[sizeof(expected_) / sizeof(expected_[0])];             \
        TEST_ASSERT_EQUAL_size_t(n_, dynarray_len(arr));                   \
        for (size_t i_ = 0; i_ < n_; i_++)                                 \
            actual_[i_] = dynarray_get((arr), i_);                         \
        TEST_ASSERT_EQUAL_INT_ARRAY(expected_, actual_, n_);               \
    } while (0)

// ---------------------------------------------------------------------------
// new / delete
// ---------------------------------------------------------------------------

void test_dynarray_new(void) {
    TEST_ASSERT_EQUAL_size_t(0, dynarray_len(a));
    TEST_ASSERT_GREATER_OR_EQUAL_size_t(dynarray_len(a), dynarray_cap(a));
}

void test_dynarray_delete_null_does_nothing(void) {
    dynarray_delete(NULL);
}

// ---------------------------------------------------------------------------
// push_back
// ---------------------------------------------------------------------------

void test_dynarray_push_back(void) {
    TEST_ASSERT_TRUE(dynarray_push_back(a, 10));
    TEST_ASSERT_TRUE(dynarray_push_back(a, 20));
    TEST_ASSERT_TRUE(dynarray_push_back(a, 30));
    ASSERT_CONTENTS(a, 10, 20, 30);
}

void test_dynarray_push_back_grows_past_the_initial_capacity(void) {
    const size_t n = 100;
    fill(a, n);

    TEST_ASSERT_EQUAL_size_t(n, dynarray_len(a));
    TEST_ASSERT_GREATER_OR_EQUAL_size_t(n, dynarray_cap(a));
    for (size_t i = 0; i < n; i++)
        TEST_ASSERT_EQUAL_INT((int)i, dynarray_get(a, i));
}

void test_dynarray_push_back_keeps_len_within_cap(void) {
    for (int i = 0; i < 1000; i++) {
        TEST_ASSERT_TRUE(dynarray_push_back(a, i));
        TEST_ASSERT_GREATER_OR_EQUAL_size_t(dynarray_len(a), dynarray_cap(a));
    }
}

void test_dynarray_push_back_grows_geometrically(void) {
    // Amortized O(1): the capacity must change only a few times, not on
    // every push.
    size_t changes = 0;
    size_t last_cap = dynarray_cap(a);

    for (int i = 0; i < 10000; i++) {
        TEST_ASSERT_TRUE(dynarray_push_back(a, i));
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

    TEST_ASSERT_EQUAL_INT(2, dynarray_pop_back(a));
    TEST_ASSERT_EQUAL_size_t(2, dynarray_len(a));
    TEST_ASSERT_EQUAL_INT(1, dynarray_pop_back(a));
    TEST_ASSERT_EQUAL_INT(0, dynarray_pop_back(a));
    TEST_ASSERT_EQUAL_size_t(0, dynarray_len(a));
}

void test_dynarray_pop_back_then_push_back(void) {
    fill(a, 3);
    dynarray_pop_back(a);
    TEST_ASSERT_TRUE(dynarray_push_back(a, 99));
    ASSERT_CONTENTS(a, 0, 1, 99);
}

void test_dynarray_pop_back_abort(void) {
    TEST_ASSERT_ABORT(dynarray_pop_back(a));  // empty

    fill(a, 1);
    dynarray_pop_back(a);                     // emptied again
    TEST_ASSERT_ABORT(dynarray_pop_back(a));
}

// ---------------------------------------------------------------------------
// get / set
// ---------------------------------------------------------------------------

void test_dynarray_get(void) {
    TEST_ASSERT_TRUE(dynarray_push_back(a, 7));
    TEST_ASSERT_TRUE(dynarray_push_back(a, 8));
    TEST_ASSERT_TRUE(dynarray_push_back(a, 9));

    TEST_ASSERT_EQUAL_INT(7, dynarray_get(a, 0));
    TEST_ASSERT_EQUAL_INT(8, dynarray_get(a, 1));
    TEST_ASSERT_EQUAL_INT(9, dynarray_get(a, 2));
}

void test_dynarray_get_abort(void) {
    TEST_ASSERT_ABORT(dynarray_get(a, 0));  // empty

    fill(a, 3);
    // (silent bug) index == len is still inside the allocation: only the
    // assert catches it.
    TEST_ASSERT_ABORT(dynarray_get(a, 3));
    TEST_ASSERT_ABORT(dynarray_get(a, SIZE_MAX));
}

void test_dynarray_set(void) {
    fill(a, 3);

    dynarray_set(a, 0, 100);
    dynarray_set(a, 2, 300);

    ASSERT_CONTENTS(a, 100, 1, 300);
}

void test_dynarray_set_abort(void) {
    TEST_ASSERT_ABORT(dynarray_set(a, 0, 1));  // empty

    fill(a, 3);
    TEST_ASSERT_ABORT(dynarray_set(a, 3, 1));  // (silent bug) index == len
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

void test_dynarray_reserve_rejects_size_overflow(void) {
    // These requests would overflow new_cap * sizeof(element). They must
    // fail cleanly, before any realloc, and leave the array usable.
    // (Assumes sizeof(dynarray_elem_t) > 1.)
    fill(a, 3);
    const size_t cap = dynarray_cap(a);
    const size_t limit = SIZE_MAX / sizeof(dynarray_elem_t);

    TEST_ASSERT_FALSE(dynarray_reserve(a, limit + 1));
    TEST_ASSERT_FALSE(dynarray_reserve(a, limit + 2));

    TEST_ASSERT_EQUAL_size_t(cap, dynarray_cap(a));
    TEST_ASSERT_TRUE(dynarray_push_back(a, 3));
    ASSERT_CONTENTS(a, 0, 1, 2, 3);
}

// ---------------------------------------------------------------------------
// with_capacity
// ---------------------------------------------------------------------------

void test_dynarray_with_capacity(void) {
    b = dynarray_with_capacity(100);

    TEST_ASSERT_NOT_NULL(b);
    TEST_ASSERT_EQUAL_size_t(0, dynarray_len(b));
    TEST_ASSERT_GREATER_OR_EQUAL_size_t(100, dynarray_cap(b));
}

void test_dynarray_with_capacity_never_reallocates_up_to_the_capacity(void) {
    b = dynarray_with_capacity(100);
    TEST_ASSERT_NOT_NULL(b);
    const size_t cap = dynarray_cap(b);

    fill(b, 100);

    TEST_ASSERT_EQUAL_size_t(cap, dynarray_cap(b));
    for (size_t i = 0; i < 100; i++)
        TEST_ASSERT_EQUAL_INT((int)i, dynarray_get(b, i));
}

void test_dynarray_with_capacity_zero_is_valid(void) {
    // Zero is a valid request, not an allocation failure.
    b = dynarray_with_capacity(0);
    TEST_ASSERT_NOT_NULL(b);
    TEST_ASSERT_EQUAL_size_t(0, dynarray_len(b));

    // It must be able to grow from whatever capacity it got.
    fill(b, 40);

    TEST_ASSERT_EQUAL_size_t(40, dynarray_len(b));
    for (size_t i = 0; i < 40; i++)
        TEST_ASSERT_EQUAL_INT((int)i, dynarray_get(b, i));
}

void test_dynarray_with_capacity_grows_from_a_tiny_capacity(void) {
    b = dynarray_with_capacity(1);
    TEST_ASSERT_NOT_NULL(b);

    fill(b, 100);

    TEST_ASSERT_EQUAL_size_t(100, dynarray_len(b));
    TEST_ASSERT_GREATER_OR_EQUAL_size_t(100, dynarray_cap(b));
    for (size_t i = 0; i < 100; i++)
        TEST_ASSERT_EQUAL_INT((int)i, dynarray_get(b, i));
}

void test_dynarray_with_capacity_large(void) {
    b = dynarray_with_capacity(100000);
    TEST_ASSERT_NOT_NULL(b);
    TEST_ASSERT_EQUAL_size_t(0, dynarray_len(b));
    TEST_ASSERT_GREATER_OR_EQUAL_size_t(100000, dynarray_cap(b));

    PUSH_ALL(b, 1, 2, 3);

    ASSERT_CONTENTS(b, 1, 2, 3);
}

void test_dynarray_with_capacity_rejects_size_overflow(void) {
    // These requests would overflow cap * sizeof(element). The result must be
    // NULL, not a tiny allocation that claims to be huge.
    // (Assumes sizeof(dynarray_elem_t) > 1.)
    const size_t limit = SIZE_MAX / sizeof(dynarray_elem_t);

    TEST_ASSERT_NULL(dynarray_with_capacity(limit + 1));
    TEST_ASSERT_NULL(dynarray_with_capacity(limit + 2));
}

// ---------------------------------------------------------------------------
// insert
// ---------------------------------------------------------------------------

void test_dynarray_insert_in_the_middle(void) {
    fill(a, 3);
    TEST_ASSERT_TRUE(dynarray_insert(a, 1, 99));
    ASSERT_CONTENTS(a, 0, 99, 1, 2);
}

void test_dynarray_insert_at_the_start(void) {
    fill(a, 3);
    TEST_ASSERT_TRUE(dynarray_insert(a, 0, 99));
    ASSERT_CONTENTS(a, 99, 0, 1, 2);
}

void test_dynarray_insert_at_the_end_appends(void) {
    fill(a, 3);
    TEST_ASSERT_TRUE(dynarray_insert(a, 3, 99));
    ASSERT_CONTENTS(a, 0, 1, 2, 99);
}

void test_dynarray_insert_into_an_empty_array(void) {
    TEST_ASSERT_TRUE(dynarray_insert(a, 0, 7));
    ASSERT_CONTENTS(a, 7);
    TEST_ASSERT_TRUE(dynarray_insert(a, 1, 8));
    ASSERT_CONTENTS(a, 7, 8);
}

void test_dynarray_insert_into_a_full_array_grows(void) {
    const size_t n = dynarray_cap(a);  // len == cap
    fill(a, n);
    TEST_ASSERT_EQUAL_size_t(dynarray_len(a), dynarray_cap(a));

    const size_t mid = n / 2;
    TEST_ASSERT_TRUE(dynarray_insert(a, mid, 999));

    TEST_ASSERT_EQUAL_size_t(n + 1, dynarray_len(a));
    TEST_ASSERT_GREATER_OR_EQUAL_size_t(n + 1, dynarray_cap(a));
    for (size_t i = 0; i < mid; i++)
        TEST_ASSERT_EQUAL_INT((int)i, dynarray_get(a, i));
    TEST_ASSERT_EQUAL_INT(999, dynarray_get(a, mid));
    for (size_t i = mid; i < n; i++)
        TEST_ASSERT_EQUAL_INT((int)i, dynarray_get(a, i + 1));
}

void test_dynarray_insert_abort(void) {
    TEST_ASSERT_ABORT(dynarray_insert(a, 1, 7));  // empty: only index 0 is valid

    fill(a, 3);
    TEST_ASSERT_ABORT(dynarray_insert(a, 4, 7));  // len + 1
}

// ---------------------------------------------------------------------------
// remove
// ---------------------------------------------------------------------------

void test_dynarray_remove_first_middle_and_last(void) {
    fill(a, 5);

    TEST_ASSERT_EQUAL_INT(0, dynarray_remove(a, 0));
    ASSERT_CONTENTS(a, 1, 2, 3, 4);

    TEST_ASSERT_EQUAL_INT(2, dynarray_remove(a, 1));
    ASSERT_CONTENTS(a, 1, 3, 4);

    TEST_ASSERT_EQUAL_INT(4, dynarray_remove(a, 2));
    ASSERT_CONTENTS(a, 1, 3);
}

void test_dynarray_remove_the_only_element(void) {
    fill(a, 1);
    TEST_ASSERT_EQUAL_INT(0, dynarray_remove(a, 0));
    TEST_ASSERT_EQUAL_size_t(0, dynarray_len(a));
}

void test_dynarray_remove_from_a_full_array(void) {
    // len == cap: moving one element too many reads past the allocation.
    const size_t n = dynarray_cap(a);
    fill(a, n);
    TEST_ASSERT_EQUAL_size_t(dynarray_len(a), dynarray_cap(a));

    TEST_ASSERT_EQUAL_INT(0, dynarray_remove(a, 0));

    TEST_ASSERT_EQUAL_size_t(n - 1, dynarray_len(a));
    TEST_ASSERT_EQUAL_INT(1, dynarray_get(a, 0));
    TEST_ASSERT_EQUAL_INT((int)(n - 1), dynarray_get(a, n - 2));
}

void test_dynarray_remove_abort(void) {
    TEST_ASSERT_ABORT(dynarray_remove(a, 0));  // empty

    fill(a, 3);
    TEST_ASSERT_ABORT(dynarray_remove(a, 3));  // index == len
}

// ---------------------------------------------------------------------------
// Combinations
// ---------------------------------------------------------------------------

void test_dynarray_insert_then_remove_restores_the_array(void) {
    fill(a, 5);
    TEST_ASSERT_TRUE(dynarray_insert(a, 2, 99));
    TEST_ASSERT_EQUAL_INT(99, dynarray_remove(a, 2));
    ASSERT_CONTENTS(a, 0, 1, 2, 3, 4);
}

void test_dynarray_independent_arrays_do_not_interfere(void) {
    b = dynarray_new();
    TEST_ASSERT_NOT_NULL(b);

    fill(a, 40);
    TEST_ASSERT_TRUE(dynarray_push_back(b, 123));
    fill(a, 5);

    ASSERT_CONTENTS(b, 123);
    TEST_ASSERT_EQUAL_size_t(45, dynarray_len(a));
}

// Differential test: applies thousands of pseudo-random operations to the
// dynarray and to a plain C array (the "model") and compares them after every
// step. The seed is fixed, so a failure is reproducible.
static uint32_t rng_state;

static uint32_t next_rand(void) {  // xorshift32
    uint32_t x = rng_state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    rng_state = x;
    return x;
}

void test_dynarray_matches_a_reference_model(void) {
    enum { MAX = 512, STEPS = 5000 };
    int model[MAX];
    size_t mlen = 0;
    rng_state = 2463534242u;

    for (int step = 0; step < STEPS; step++) {
        switch (next_rand() % 8) {
        case 0:
        case 1:
        case 2: {  // push_back
            if (mlen == MAX) break;
            const int v = (int)(next_rand() % 1000);
            TEST_ASSERT_TRUE(dynarray_push_back(a, v));
            model[mlen++] = v;
            break;
        }
        case 3:
        case 4: {  // insert at a random position (0..len)
            if (mlen == MAX) break;
            const size_t i = next_rand() % (mlen + 1);
            const int v = (int)(next_rand() % 1000);
            TEST_ASSERT_TRUE(dynarray_insert(a, i, v));
            memmove(&model[i + 1], &model[i], (mlen - i) * sizeof(int));
            model[i] = v;
            mlen++;
            break;
        }
        case 5: {  // remove at a random position
            if (mlen == 0) break;
            const size_t i = next_rand() % mlen;
            TEST_ASSERT_EQUAL_INT(model[i], dynarray_remove(a, i));
            memmove(&model[i], &model[i + 1], (mlen - i - 1) * sizeof(int));
            mlen--;
            break;
        }
        case 6: {  // pop_back
            if (mlen == 0) break;
            TEST_ASSERT_EQUAL_INT(model[mlen - 1], dynarray_pop_back(a));
            mlen--;
            break;
        }
        default: {  // set
            if (mlen == 0) break;
            const size_t i = next_rand() % mlen;
            const int v = (int)(next_rand() % 1000);
            dynarray_set(a, i, v);
            model[i] = v;
            break;
        }
        }

        TEST_ASSERT_EQUAL_size_t(mlen, dynarray_len(a));
        TEST_ASSERT_GREATER_OR_EQUAL_size_t(mlen, dynarray_cap(a));
        for (size_t i = 0; i < mlen; i++)
            TEST_ASSERT_EQUAL_INT_MESSAGE(model[i], dynarray_get(a, i),
                                          "content diverged from the model");
    }
}

// Runs the differential test above from several starting capacities, tiny
// ones included, so growth, insert and remove at len == cap happen at many
// different moments. (The sequence of operations is the same every time.)
void test_dynarray_with_capacity_matches_a_reference_model(void) {
    const size_t caps[] = {0, 1, 2, 3, 7, 16, 100};

    for (size_t i = 0; i < sizeof(caps) / sizeof(caps[0]); i++) {
        dynarray_delete(a);
        a = dynarray_with_capacity(caps[i]);
        TEST_ASSERT_NOT_NULL(a);
        test_dynarray_matches_a_reference_model();
    }
}

// ---------------------------------------------------------------------------
// empty / clear
// ---------------------------------------------------------------------------

void test_dynarray_empty(void) {
    TEST_ASSERT_TRUE(dynarray_empty(a));

    TEST_ASSERT_TRUE(dynarray_push_back(a, 1));
    TEST_ASSERT_FALSE(dynarray_empty(a));

    dynarray_pop_back(a);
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
    TEST_ASSERT_ABORT(dynarray_get(a, 2));  // (silent bug) old elements: out
}

// ---------------------------------------------------------------------------
// front / back
// ---------------------------------------------------------------------------

void test_dynarray_front_and_back(void) {
    fill(a, 5);

    TEST_ASSERT_EQUAL_INT(0, dynarray_front(a));
    TEST_ASSERT_EQUAL_INT(4, dynarray_back(a));
}

void test_dynarray_front_and_back_of_a_single_element(void) {
    TEST_ASSERT_TRUE(dynarray_push_back(a, 42));

    TEST_ASSERT_EQUAL_INT(42, dynarray_front(a));
    TEST_ASSERT_EQUAL_INT(42, dynarray_back(a));
}

void test_dynarray_front_and_back_follow_the_changes(void) {
    fill(a, 3);                                    // 0 1 2

    TEST_ASSERT_TRUE(dynarray_insert(a, 0, 90));   // 90 0 1 2
    TEST_ASSERT_EQUAL_INT(90, dynarray_front(a));

    TEST_ASSERT_TRUE(dynarray_push_back(a, 91));   // 90 0 1 2 91
    TEST_ASSERT_EQUAL_INT(91, dynarray_back(a));

    dynarray_pop_back(a);                          // 90 0 1 2
    TEST_ASSERT_EQUAL_INT(2, dynarray_back(a));

    dynarray_remove(a, 0);                         // 0 1 2
    TEST_ASSERT_EQUAL_INT(0, dynarray_front(a));
}

void test_dynarray_front_and_back_abort(void) {
    TEST_ASSERT_ABORT(dynarray_front(a));
    TEST_ASSERT_ABORT(dynarray_back(a));

    // (silent bug) the old elements are still in memory after clear().
    fill(a, 3);
    dynarray_clear(a);
    TEST_ASSERT_ABORT(dynarray_front(a));
    TEST_ASSERT_ABORT(dynarray_back(a));
}

// ---------------------------------------------------------------------------
// find
// ---------------------------------------------------------------------------

void test_dynarray_find(void) {
    PUSH_ALL(a, 5, 3, 8, 3, 1);

    TEST_ASSERT_EQUAL_INT64(0, dynarray_find(a, 5));
    TEST_ASSERT_EQUAL_INT64(2, dynarray_find(a, 8));
    TEST_ASSERT_EQUAL_INT64(4, dynarray_find(a, 1));
}

void test_dynarray_find_returns_the_first_occurrence(void) {
    PUSH_ALL(a, 5, 3, 8, 3, 1);

    TEST_ASSERT_EQUAL_INT64(1, dynarray_find(a, 3));
}

void test_dynarray_find_missing_value(void) {
    TEST_ASSERT_EQUAL_INT64(-1, dynarray_find(a, 1));  // empty

    PUSH_ALL(a, 5, 3, 8);
    TEST_ASSERT_EQUAL_INT64(-1, dynarray_find(a, 99));
}

void test_dynarray_find_in_a_grown_array(void) {
    fill(a, 100);

    TEST_ASSERT_EQUAL_INT64(0, dynarray_find(a, 0));
    TEST_ASSERT_EQUAL_INT64(57, dynarray_find(a, 57));
    TEST_ASSERT_EQUAL_INT64(99, dynarray_find(a, 99));
    TEST_ASSERT_EQUAL_INT64(-1, dynarray_find(a, 100));
}

void test_dynarray_find_ignores_removed_elements(void) {
    // (silent bug) removed values may still be in memory past len.
    PUSH_ALL(a, 10, 20, 30);
    dynarray_pop_back(a);
    TEST_ASSERT_EQUAL_INT64(-1, dynarray_find(a, 30));

    dynarray_clear(a);
    TEST_ASSERT_EQUAL_INT64(-1, dynarray_find(a, 10));
}

// ---------------------------------------------------------------------------
// clone
// ---------------------------------------------------------------------------

void test_dynarray_clone_has_the_same_elements(void) {
    fill(a, 5);

    b = dynarray_clone(a);

    TEST_ASSERT_NOT_NULL(b);
    TEST_ASSERT_TRUE(b != a);
    ASSERT_CONTENTS(b, 0, 1, 2, 3, 4);
    ASSERT_CONTENTS(a, 0, 1, 2, 3, 4);  // the original is untouched
}

void test_dynarray_clone_is_independent_of_the_original(void) {
    fill(a, 5);
    b = dynarray_clone(a);
    TEST_ASSERT_NOT_NULL(b);

    dynarray_set(a, 0, 100);
    TEST_ASSERT_TRUE(dynarray_push_back(a, 5));
    dynarray_pop_back(b);
    dynarray_set(b, 1, 200);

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
        TEST_ASSERT_EQUAL_INT((int)i, dynarray_get(b, i));

    // Both keep growing without interfering with each other.
    TEST_ASSERT_TRUE(dynarray_push_back(a, -1));
    TEST_ASSERT_TRUE(dynarray_push_back(b, -2));
    TEST_ASSERT_EQUAL_INT(-1, dynarray_get(a, n));
    TEST_ASSERT_EQUAL_INT(-2, dynarray_get(b, n));
}

void test_dynarray_clone_survives_deleting_the_original(void) {
    fill(a, 30);
    b = dynarray_clone(a);
    TEST_ASSERT_NOT_NULL(b);

    dynarray_delete(a);  // a clone sharing the buffer would break here
    a = NULL;

    for (size_t i = 0; i < 30; i++)
        TEST_ASSERT_EQUAL_INT((int)i, dynarray_get(b, i));
}

// ---------------------------------------------------------------------------
// equals
// ---------------------------------------------------------------------------

void test_dynarray_equals(void) {
    PUSH_ALL(a, 1, 2, 3);
    b = dynarray_new();
    TEST_ASSERT_NOT_NULL(b);
    PUSH_ALL(b, 1, 2, 3);

    TEST_ASSERT_TRUE(dynarray_equals(a, b));
    TEST_ASSERT_TRUE(dynarray_equals(b, a));
    TEST_ASSERT_TRUE(dynarray_equals(a, a));
}

void test_dynarray_equals_two_empty_arrays(void) {
    b = dynarray_new();
    TEST_ASSERT_NOT_NULL(b);

    TEST_ASSERT_TRUE(dynarray_equals(a, b));
}

void test_dynarray_equals_with_different_lengths(void) {
    PUSH_ALL(a, 1, 2, 3);
    b = dynarray_new();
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
    b = dynarray_new();
    TEST_ASSERT_NOT_NULL(b);
    PUSH_ALL(b, 9, 2, 3);                      // first differs
    TEST_ASSERT_FALSE(dynarray_equals(a, b));
    TEST_ASSERT_FALSE(dynarray_equals(b, a));

    dynarray_set(b, 0, 1);
    dynarray_set(b, 1, 9);                     // middle differs
    TEST_ASSERT_FALSE(dynarray_equals(a, b));

    dynarray_set(b, 1, 2);
    dynarray_set(b, 2, 9);                     // last differs
    TEST_ASSERT_FALSE(dynarray_equals(a, b));

    dynarray_set(b, 2, 3);                     // now equal again
    TEST_ASSERT_TRUE(dynarray_equals(a, b));
}

void test_dynarray_equals_ignores_the_capacity(void) {
    PUSH_ALL(a, 1, 2, 3);
    b = dynarray_new();
    TEST_ASSERT_NOT_NULL(b);
    PUSH_ALL(b, 1, 2, 3);
    TEST_ASSERT_TRUE(dynarray_reserve(b, 1000));

    TEST_ASSERT_TRUE(dynarray_equals(a, b));
}

void test_dynarray_equals_ignores_removed_elements(void) {
    // (silent bug) the 4 stays in memory past len after pop_back().
    PUSH_ALL(a, 1, 2, 3, 4);
    dynarray_pop_back(a);
    b = dynarray_new();
    TEST_ASSERT_NOT_NULL(b);
    PUSH_ALL(b, 1, 2, 3);

    TEST_ASSERT_TRUE(dynarray_equals(a, b));
}

// Differential test for empty/front/back/find/clone/equals. Values are small
// (0..49) so duplicates and hits are common.
void test_dynarray_queries_match_a_reference_model(void) {
    enum { MAX = 300, STEPS = 2000 };
    int model[MAX];
    size_t mlen = 0;
    rng_state = 88172645u;

    for (int step = 0; step < STEPS; step++) {
        switch (next_rand() % 6) {
        case 0:
        case 1: {  // push_back
            if (mlen == MAX) break;
            const int v = (int)(next_rand() % 50);
            TEST_ASSERT_TRUE(dynarray_push_back(a, v));
            model[mlen++] = v;
            break;
        }
        case 2: {  // insert
            if (mlen == MAX) break;
            const size_t i = next_rand() % (mlen + 1);
            const int v = (int)(next_rand() % 50);
            TEST_ASSERT_TRUE(dynarray_insert(a, i, v));
            memmove(&model[i + 1], &model[i], (mlen - i) * sizeof(int));
            model[i] = v;
            mlen++;
            break;
        }
        case 3: {  // remove
            if (mlen == 0) break;
            const size_t i = next_rand() % mlen;
            dynarray_remove(a, i);
            memmove(&model[i], &model[i + 1], (mlen - i - 1) * sizeof(int));
            mlen--;
            break;
        }
        case 4: {  // pop_back
            if (mlen == 0) break;
            dynarray_pop_back(a);
            mlen--;
            break;
        }
        default: {  // clear, now and then
            if (next_rand() % 25 == 0) {
                dynarray_clear(a);
                mlen = 0;
            }
            break;
        }
        }

        TEST_ASSERT_EQUAL_INT(mlen == 0 ? 1 : 0, dynarray_empty(a) ? 1 : 0);
        if (mlen > 0) {
            TEST_ASSERT_EQUAL_INT(model[0], dynarray_front(a));
            TEST_ASSERT_EQUAL_INT(model[mlen - 1], dynarray_back(a));
        }

        const int probe = (int)(next_rand() % 50);
        ssize_t expected = -1;
        for (size_t i = 0; i < mlen; i++) {
            if (model[i] == probe) {
                expected = (ssize_t)i;
                break;
            }
        }
        TEST_ASSERT_EQUAL_INT64(expected, dynarray_find(a, probe));

        if (step % 100 == 0) {
            dynarray_delete(b);  // NULL on the first pass: does nothing
            b = dynarray_clone(a);
            TEST_ASSERT_NOT_NULL(b);
            TEST_ASSERT_TRUE(dynarray_equals(a, b));
            TEST_ASSERT_TRUE(dynarray_equals(b, a));
            if (mlen > 0) {  // changing one element must make them differ
                const size_t i = mlen / 2;
                dynarray_set(b, i, dynarray_get(b, i) + 1);
                TEST_ASSERT_FALSE(dynarray_equals(a, b));
            }
        }
    }
}

// ---------------------------------------------------------------------------

int main(void) {
    UNITY_BEGIN();

    RUN_TEST(test_dynarray_new);
    RUN_TEST(test_dynarray_delete_null_does_nothing);

    RUN_TEST(test_dynarray_push_back);
    RUN_TEST(test_dynarray_push_back_grows_past_the_initial_capacity);
    RUN_TEST(test_dynarray_push_back_keeps_len_within_cap);
    RUN_TEST(test_dynarray_push_back_grows_geometrically);

    RUN_TEST(test_dynarray_pop_back);
    RUN_TEST(test_dynarray_pop_back_then_push_back);
    RUN_TEST(test_dynarray_pop_back_abort);

    RUN_TEST(test_dynarray_get);
    RUN_TEST(test_dynarray_get_abort);
    RUN_TEST(test_dynarray_set);
    RUN_TEST(test_dynarray_set_abort);

    RUN_TEST(test_dynarray_reserve_grows_and_keeps_the_elements);
    RUN_TEST(test_dynarray_reserve_with_enough_capacity_succeeds_and_does_nothing);
    RUN_TEST(test_dynarray_reserve_rejects_size_overflow);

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
    RUN_TEST(test_dynarray_insert_into_a_full_array_grows);
    RUN_TEST(test_dynarray_insert_abort);

    RUN_TEST(test_dynarray_remove_first_middle_and_last);
    RUN_TEST(test_dynarray_remove_the_only_element);
    RUN_TEST(test_dynarray_remove_from_a_full_array);
    RUN_TEST(test_dynarray_remove_abort);

    RUN_TEST(test_dynarray_insert_then_remove_restores_the_array);
    RUN_TEST(test_dynarray_independent_arrays_do_not_interfere);
    RUN_TEST(test_dynarray_matches_a_reference_model);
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
    RUN_TEST(test_dynarray_queries_match_a_reference_model);

    return UNITY_END();
}
