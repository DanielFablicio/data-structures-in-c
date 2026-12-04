#include "framework/unity.h"
#include "custom_asserts.h"
#include "../adts/stack_adt.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>

// Notes:
//   - The stack is generic (elements are elem_size raw bytes). Most tests use
//     int elements through the helpers below; the "Generic elements" section
//     covers other sizes, structs and the 'out' parameters.
//   - NULL arguments are not tested: they are not checked with assert().
//   - The *_abort tests rely on assert(): do NOT compile with -DNDEBUG.
//   - Tests marked "(silent bug)" cover mistakes that ASan alone cannot see,
//     because the memory read is still inside the allocation.
//   - Only the stack's own functions are used as oracles (push/pop/len...).

static stack_adt_t *s = NULL;  // a stack of int, created in setUp
static stack_adt_t *t = NULL;  // free for each test to use

void setUp(void) {
    s = stack_new(sizeof(int));
    TEST_ASSERT_NOT_NULL(s);
}

void tearDown(void) {
    stack_delete(s);
    s = NULL;
    stack_delete(t);
    t = NULL;
}

// ---------------------------------------------------------------------------
// Helpers: stacks of int
// ---------------------------------------------------------------------------

static bool push_int(stack_adt_t *st, int v) { return stack_push(st, &v); }

static int pop_int(stack_adt_t *st) {
    int v;
    stack_pop(st, &v);
    return v;
}

static int peek_int(const stack_adt_t *st) {
    int v;
    stack_peek(st, &v);
    return v;
}

// Pushes 0, 1, ..., n-1 (so n-1 ends on top).
static void fill(stack_adt_t *st, size_t n) {
    for (size_t i = 0; i < n; i++)
        TEST_ASSERT_TRUE(push_int(st, (int)i));
}

// ---------------------------------------------------------------------------
// new / with_capacity / delete
// ---------------------------------------------------------------------------

void test_stack_new(void) {
    TEST_ASSERT_EQUAL_size_t(0, stack_len(s));
    TEST_ASSERT_TRUE(stack_empty(s));
    TEST_ASSERT_EQUAL_size_t(sizeof(int), stack_elem_size(s));
}

void test_stack_elem_size(void) {
    t = stack_new(24);
    TEST_ASSERT_NOT_NULL(t);
    TEST_ASSERT_EQUAL_size_t(24, stack_elem_size(t));
}

void test_stack_new_aborts_for_a_zero_element_size(void) {
    TEST_ASSERT_ABORT(stack_new(0));
    TEST_ASSERT_ABORT(stack_with_capacity(0, 10));
}

void test_stack_delete_null_does_nothing(void) {
    stack_delete(NULL);
}

void test_stack_with_capacity(void) {
    t = stack_with_capacity(sizeof(int), 100);

    TEST_ASSERT_NOT_NULL(t);
    TEST_ASSERT_EQUAL_size_t(0, stack_len(t));
    TEST_ASSERT_TRUE(stack_empty(t));
    TEST_ASSERT_EQUAL_size_t(sizeof(int), stack_elem_size(t));

    fill(t, 100);
    TEST_ASSERT_EQUAL_size_t(100, stack_len(t));
}

void test_stack_with_capacity_zero_is_valid(void) {
    // Zero is a valid request, not an allocation failure.
    t = stack_with_capacity(sizeof(int), 0);
    TEST_ASSERT_NOT_NULL(t);
    TEST_ASSERT_TRUE(stack_empty(t));

    fill(t, 40);  // must be able to grow from whatever it got
    TEST_ASSERT_EQUAL_size_t(40, stack_len(t));
    TEST_ASSERT_EQUAL_INT(39, peek_int(t));
}

void test_stack_with_capacity_rejects_size_overflow(void) {
    // cap * elem_size would overflow: NULL, not a tiny allocation that
    // claims to be huge.
    TEST_ASSERT_NULL(stack_with_capacity(sizeof(int), SIZE_MAX / sizeof(int) + 1));
    TEST_ASSERT_NULL(stack_with_capacity(1000, SIZE_MAX / 1000 + 1));
    TEST_ASSERT_NULL(stack_with_capacity(SIZE_MAX / 2 + 1, 2));
    TEST_ASSERT_NULL(stack_with_capacity(SIZE_MAX / 2 + 1, 0));  // huge elements
}

// ---------------------------------------------------------------------------
// push / pop / peek
// ---------------------------------------------------------------------------

void test_stack_push_increases_len(void) {
    TEST_ASSERT_TRUE(push_int(s, 10));
    TEST_ASSERT_EQUAL_size_t(1, stack_len(s));
    TEST_ASSERT_FALSE(stack_empty(s));

    TEST_ASSERT_TRUE(push_int(s, 20));
    TEST_ASSERT_EQUAL_size_t(2, stack_len(s));
}

void test_stack_pop_returns_elements_in_lifo_order(void) {
    fill(s, 3);  // 0 1 2 (2 on top)

    TEST_ASSERT_EQUAL_INT(2, pop_int(s));
    TEST_ASSERT_EQUAL_size_t(2, stack_len(s));
    TEST_ASSERT_EQUAL_INT(1, pop_int(s));
    TEST_ASSERT_EQUAL_INT(0, pop_int(s));
    TEST_ASSERT_EQUAL_size_t(0, stack_len(s));
    TEST_ASSERT_TRUE(stack_empty(s));
}

void test_stack_push_copies_the_element(void) {
    int x = 1;
    TEST_ASSERT_TRUE(stack_push(s, &x));

    x = 2;  // changing the source must not change the stack

    TEST_ASSERT_EQUAL_INT(1, peek_int(s));
}

void test_stack_push_grows_past_the_initial_capacity(void) {
    const size_t n = 1000;
    fill(s, n);

    TEST_ASSERT_EQUAL_size_t(n, stack_len(s));
    for (size_t i = n; i > 0; i--)
        TEST_ASSERT_EQUAL_INT((int)(i - 1), pop_int(s));
    TEST_ASSERT_TRUE(stack_empty(s));
}

void test_stack_pop_with_a_null_out_discards_the_top(void) {
    fill(s, 3);

    stack_pop(s, NULL);

    TEST_ASSERT_EQUAL_size_t(2, stack_len(s));
    TEST_ASSERT_EQUAL_INT(1, peek_int(s));
}

void test_stack_pop_abort(void) {
    TEST_ASSERT_ABORT(pop_int(s));          // empty
    TEST_ASSERT_ABORT(stack_pop(s, NULL));

    // (silent bug) the old element is still in memory after the pop.
    fill(s, 1);
    pop_int(s);
    TEST_ASSERT_ABORT(pop_int(s));
}

void test_stack_peek_shows_the_top_without_removing_it(void) {
    fill(s, 3);

    TEST_ASSERT_EQUAL_INT(2, peek_int(s));
    TEST_ASSERT_EQUAL_INT(2, peek_int(s));
    TEST_ASSERT_EQUAL_size_t(3, stack_len(s));
}

void test_stack_peek_follows_push_and_pop(void) {
    TEST_ASSERT_TRUE(push_int(s, 1));
    TEST_ASSERT_EQUAL_INT(1, peek_int(s));
    TEST_ASSERT_TRUE(push_int(s, 2));
    TEST_ASSERT_EQUAL_INT(2, peek_int(s));
    pop_int(s);
    TEST_ASSERT_EQUAL_INT(1, peek_int(s));
}

void test_stack_peek_abort(void) {
    TEST_ASSERT_ABORT(peek_int(s));  // empty

    // (silent bug) old elements are still in memory after pop and clear.
    fill(s, 2);
    pop_int(s);
    pop_int(s);
    TEST_ASSERT_ABORT(peek_int(s));

    fill(s, 3);
    stack_clear(s);
    TEST_ASSERT_ABORT(peek_int(s));
}

void test_stack_pop_then_push_reuses_the_top(void) {
    fill(s, 3);
    pop_int(s);
    TEST_ASSERT_TRUE(push_int(s, 99));

    TEST_ASSERT_EQUAL_INT(99, pop_int(s));
    TEST_ASSERT_EQUAL_INT(1, pop_int(s));
    TEST_ASSERT_EQUAL_INT(0, pop_int(s));
}

// ---------------------------------------------------------------------------
// empty / clear
// ---------------------------------------------------------------------------

void test_stack_empty(void) {
    TEST_ASSERT_TRUE(stack_empty(s));
    TEST_ASSERT_TRUE(push_int(s, 1));
    TEST_ASSERT_FALSE(stack_empty(s));
    pop_int(s);
    TEST_ASSERT_TRUE(stack_empty(s));
}

void test_stack_clear(void) {
    fill(s, 5);

    stack_clear(s);

    TEST_ASSERT_EQUAL_size_t(0, stack_len(s));
    TEST_ASSERT_TRUE(stack_empty(s));
}

void test_stack_clear_on_an_empty_stack_does_nothing(void) {
    stack_clear(s);
    TEST_ASSERT_EQUAL_size_t(0, stack_len(s));
}

void test_stack_can_be_reused_after_clear(void) {
    fill(s, 20);
    stack_clear(s);

    TEST_ASSERT_TRUE(push_int(s, 7));
    TEST_ASSERT_TRUE(push_int(s, 8));

    TEST_ASSERT_EQUAL_size_t(2, stack_len(s));
    TEST_ASSERT_EQUAL_INT(8, pop_int(s));
    TEST_ASSERT_EQUAL_INT(7, pop_int(s));
    TEST_ASSERT_TRUE(stack_empty(s));
}

void test_stack_independent_stacks_do_not_interfere(void) {
    t = stack_new(sizeof(int));
    TEST_ASSERT_NOT_NULL(t);

    fill(s, 40);
    TEST_ASSERT_TRUE(push_int(t, 123));
    fill(s, 5);

    TEST_ASSERT_EQUAL_size_t(1, stack_len(t));
    TEST_ASSERT_EQUAL_INT(123, peek_int(t));
    TEST_ASSERT_EQUAL_size_t(45, stack_len(s));
}

// ---------------------------------------------------------------------------
// Differential test: random operations against a plain C array
// ---------------------------------------------------------------------------

static uint32_t rng_state;

static uint32_t next_rand(void) {  // xorshift32
    uint32_t x = rng_state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    rng_state = x;
    return x;
}

static void check_against_model(stack_adt_t *st, uint32_t seed, int steps) {
    enum { MAX = 500 };
    int model[MAX];
    size_t mlen = 0;
    rng_state = seed;

    for (int step = 0; step < steps; step++) {
        switch (next_rand() % 4) {
        case 0:
        case 1: {  // push
            if (mlen == MAX) break;
            const int v = (int)(next_rand() % 1000);
            TEST_ASSERT_TRUE(push_int(st, v));
            model[mlen++] = v;
            break;
        }
        case 2:  // pop
            if (mlen == 0) break;
            TEST_ASSERT_EQUAL_INT(model[mlen - 1], pop_int(st));
            mlen--;
            break;
        default:  // clear, now and then
            if (next_rand() % 20 == 0) {
                stack_clear(st);
                mlen = 0;
            }
            break;
        }

        TEST_ASSERT_EQUAL_size_t(mlen, stack_len(st));
        TEST_ASSERT_EQUAL_INT(mlen == 0 ? 1 : 0, stack_empty(st) ? 1 : 0);
        if (mlen > 0)
            TEST_ASSERT_EQUAL_INT(model[mlen - 1], peek_int(st));
    }
}

void test_stack_matches_a_reference_model(void) {
    check_against_model(s, 2463534242u, 20000);
}

void test_stack_with_capacity_matches_a_reference_model(void) {
    const size_t caps[] = {0, 1, 2, 3, 7, 16, 100};

    for (size_t i = 0; i < sizeof(caps) / sizeof(caps[0]); i++) {
        stack_delete(s);
        s = stack_with_capacity(sizeof(int), caps[i]);
        TEST_ASSERT_NOT_NULL(s);
        check_against_model(s, 88172645u + (uint32_t)i, 5000);
    }
}

// ---------------------------------------------------------------------------
// Generic elements: other sizes, structs, 'out' parameters
// ---------------------------------------------------------------------------

#define MAX_ES 1000

static void make_pattern(unsigned char *dst, size_t es, unsigned seed) {
    for (size_t k = 0; k < es; k++)
        dst[k] = (unsigned char)(seed * 31u + (unsigned)k * 7u + 1u);
}

// Pushes 100 patterned elements of 'es' bytes, then checks peek and pop
// return them whole, in reverse order.
static void check_element_size(size_t es) {
    unsigned char el[MAX_ES], got[MAX_ES];

    t = stack_new(es);
    TEST_ASSERT_NOT_NULL(t);
    TEST_ASSERT_EQUAL_size_t(es, stack_elem_size(t));

    for (unsigned i = 0; i < 100; i++) {
        make_pattern(el, es, i);
        TEST_ASSERT_TRUE(stack_push(t, el));
    }
    TEST_ASSERT_EQUAL_size_t(100, stack_len(t));

    for (unsigned i = 100; i > 0; i--) {
        make_pattern(el, es, i - 1);

        stack_peek(t, got);
        TEST_ASSERT_EQUAL_MEMORY(el, got, es);

        stack_pop(t, got);
        TEST_ASSERT_EQUAL_MEMORY(el, got, es);
    }
    TEST_ASSERT_TRUE(stack_empty(t));
}

void test_stack_elements_of_1_byte(void)     { check_element_size(1); }
void test_stack_elements_of_3_bytes(void)    { check_element_size(3); }  // odd size
void test_stack_elements_of_8_bytes(void)    { check_element_size(8); }
void test_stack_elements_of_24_bytes(void)   { check_element_size(24); }
void test_stack_elements_of_1000_bytes(void) { check_element_size(1000); }

// 'out' must receive exactly elem_size bytes, no more: canary bytes follow
// the element.
void test_stack_out_parameters_write_exactly_elem_size_bytes(void) {
    unsigned char out[16];
    fill(s, 2);  // 0 1

    memset(out, 0xAA, sizeof out);
    stack_peek(s, out);
    TEST_ASSERT_EQUAL_INT(1, *(int *)out);  // 'out' is aligned: it is an int-sized prefix
    for (size_t k = sizeof(int); k < sizeof out; k++)
        TEST_ASSERT_EQUAL_HEX8(0xAA, out[k]);

    memset(out, 0xAA, sizeof out);
    stack_pop(s, out);
    TEST_ASSERT_EQUAL_INT(1, *(int *)out);
    for (size_t k = sizeof(int); k < sizeof out; k++)
        TEST_ASSERT_EQUAL_HEX8(0xAA, out[k]);
}

struct record {
    char name[10];
    int id;
    double score;
};

void test_stack_stores_structs(void) {
    t = stack_new(sizeof(struct record));
    TEST_ASSERT_NOT_NULL(t);

    for (int i = 0; i < 40; i++) {
        struct record r;
        memset(&r, 0, sizeof r);
        snprintf(r.name, sizeof r.name, "item%d", i);
        r.id = i;
        r.score = i * 1.5;
        TEST_ASSERT_TRUE(stack_push(t, &r));
    }

    struct record got;
    stack_peek(t, &got);
    TEST_ASSERT_EQUAL_STRING("item39", got.name);

    for (int i = 39; i >= 0; i--) {
        stack_pop(t, &got);
        char expected[10];
        snprintf(expected, sizeof expected, "item%d", i);
        TEST_ASSERT_EQUAL_STRING(expected, got.name);
        TEST_ASSERT_EQUAL_INT(i, got.id);
        TEST_ASSERT_TRUE(got.score == i * 1.5);
    }
    TEST_ASSERT_TRUE(stack_empty(t));
}

// ---------------------------------------------------------------------------

int main(void) {
    UNITY_BEGIN();

    RUN_TEST(test_stack_new);
    RUN_TEST(test_stack_elem_size);
    RUN_TEST(test_stack_new_aborts_for_a_zero_element_size);
    RUN_TEST(test_stack_delete_null_does_nothing);
    RUN_TEST(test_stack_with_capacity);
    RUN_TEST(test_stack_with_capacity_zero_is_valid);
    RUN_TEST(test_stack_with_capacity_rejects_size_overflow);

    RUN_TEST(test_stack_push_increases_len);
    RUN_TEST(test_stack_pop_returns_elements_in_lifo_order);
    RUN_TEST(test_stack_push_copies_the_element);
    RUN_TEST(test_stack_push_grows_past_the_initial_capacity);
    RUN_TEST(test_stack_pop_with_a_null_out_discards_the_top);
    RUN_TEST(test_stack_pop_abort);
    RUN_TEST(test_stack_peek_shows_the_top_without_removing_it);
    RUN_TEST(test_stack_peek_follows_push_and_pop);
    RUN_TEST(test_stack_peek_abort);
    RUN_TEST(test_stack_pop_then_push_reuses_the_top);

    RUN_TEST(test_stack_empty);
    RUN_TEST(test_stack_clear);
    RUN_TEST(test_stack_clear_on_an_empty_stack_does_nothing);
    RUN_TEST(test_stack_can_be_reused_after_clear);
    RUN_TEST(test_stack_independent_stacks_do_not_interfere);

    RUN_TEST(test_stack_matches_a_reference_model);
    RUN_TEST(test_stack_with_capacity_matches_a_reference_model);

    RUN_TEST(test_stack_elements_of_1_byte);
    RUN_TEST(test_stack_elements_of_3_bytes);
    RUN_TEST(test_stack_elements_of_8_bytes);
    RUN_TEST(test_stack_elements_of_24_bytes);
    RUN_TEST(test_stack_elements_of_1000_bytes);
    RUN_TEST(test_stack_out_parameters_write_exactly_elem_size_bytes);
    RUN_TEST(test_stack_stores_structs);

    return UNITY_END();
}
