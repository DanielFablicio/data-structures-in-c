#include "framework/unity.h"
#include "custom_asserts.h"
#include "../adts/string_adt.h"
#include <string.h>

string_t s1 = NULL;
string_t s2 = NULL;

void setUp(void) {}

void tearDown(void) {
    if (s1 != NULL) {
        string_delete(s1);
        s1 = NULL;
    }
    if (s2 != NULL) {
        string_delete(s2);
        s2 = NULL;
    }
}

void test_string_new(void) {
    s1 = string_new();

    TEST_ASSERT(string_len(s1) == 0);
    TEST_ASSERT(string_cap(s1) > 0);
    TEST_ASSERT(string_cstr(s1)[0] == '\0');
}

void test_string_init(void) {
    const char *cstr = "Example sentence.";
    const size_t len = strlen(cstr);

    s1 = string_init(cstr);

    TEST_ASSERT_EQUAL_STRING(cstr, string_cstr(s1));
    TEST_ASSERT_EQUAL_size_t(len, string_len(s1));
    TEST_ASSERT(string_cap(s1) >= (len + 1));
}

void test_string_init_abort(void) {
    TEST_ASSERT_ABORT(string_init(NULL));
}

void test_string_get(void) {
    s1 = string_init("creative string\n");
    TEST_ASSERT_EQUAL_CHAR('c', string_get(s1, 0));
    TEST_ASSERT_EQUAL_CHAR(' ', string_get(s1, 8));
    TEST_ASSERT_EQUAL_CHAR('\n', string_get(s1, 15));
}

void test_string_get_abort(void) {
    s1 = string_init("creative string\n");
    TEST_ASSERT_ABORT(string_get(NULL, 0));
    TEST_ASSERT_ABORT(string_get(s1, 16));
    TEST_ASSERT_ABORT(string_get(s1, -1));
}

void test_string_set(void) {
    const char *s = "ctring";
    s1 = string_init(s);
    string_set(s1, 0, 's');
    string_set(s1, 2, 'o');
    string_set(s1, 5, 'k');
    TEST_ASSERT_EQUAL_STRING("stoink", string_cstr(s1));
}

void test_string_set_abort(void) {
    s1 = string_init("string");
    TEST_ASSERT_ABORT(string_set(NULL, 0, 'a'));
    TEST_ASSERT_ABORT(string_set(s1, 6, 't'));
}

void test_string_cstr(void) {
    const char *s = "example";
    s1 = string_init(s);
    TEST_ASSERT_EQUAL_STRING(s, string_cstr(s1));
}

void test_string_cstr_abort(void) {
    TEST_ASSERT_ABORT(string_cstr(NULL));
}

void test_string_grow(void) {
    s1 = string_init("abcd");
    // const size_t bcap = string_cap(s1);
    const size_t new_cap = 10;

    string_grow(s1, new_cap);

    TEST_ASSERT_GREATER_OR_EQUAL_size_t(new_cap, string_cap(s1));
}

void test_string_grow_does_not_reduce_cap_when_passed_a_value_smaller_than_the_current_cap(void) {
    s1 = string_init("Example string");
    const size_t bcap = string_cap(s1);
    const size_t new_cap = 8;

    string_grow(s1, new_cap);

    TEST_ASSERT_GREATER_OR_EQUAL_size_t(bcap, string_cap(s1));
}

void test_string_grow_abort(void) {
    string_grow(NULL, 0);
}

void test_string_insert(void) {
    s1 = string_init("to be question");

    const char *cstr = "the ";
    string_insert(s1, 6, cstr);

    const char *expected = "to be the question";
    size_t expected_len = strlen(expected);

    TEST_ASSERT_EQUAL_STRING(expected, string_cstr(s1));
    TEST_ASSERT_EQUAL_size_t(expected_len, string_len(s1));
}

void test_string_erase_1(void) {
    s1 = string_init("This is an example sentence.");
    string_erase(s1, 10, 8);

    const char *expected = "This is an sentence.";
    const size_t expected_len = strlen(expected);

    TEST_ASSERT_EQUAL_STRING(expected, string_cstr(s1));
    TEST_ASSERT_EQUAL_size_t(expected_len, string_len(s1));
}

void test_string_erase_2(void) {
    s1 = string_init("This is an example sentence.");
    string_erase(s1, 18, 9);

    const char *expected = "This is an example.";
    const size_t expected_len = strlen(expected);

    TEST_ASSERT_EQUAL_STRING(expected, string_cstr(s1));
    TEST_ASSERT_EQUAL_size_t(expected_len, string_len(s1));
}

void test_string_erase_3(void) {
    s1 = string_init("This is an example sentence.");
    string_erase(s1, 20, 0);

    const char *expected = "This is an example sentence.";
    const size_t expected_len = strlen(expected);

    TEST_ASSERT_EQUAL_STRING(expected, string_cstr(s1));
    TEST_ASSERT_EQUAL_size_t(expected_len, string_len(s1));
}

void test_string_erase_abort(void) {
    s1 = string_init("This");
    s2 = string_new();
    TEST_ASSERT_ABORT(string_erase(s1, 20, 0));
    TEST_ASSERT_ABORT(string_erase(s1, 2, 3));
    TEST_ASSERT_ABORT(string_erase(s2, 0, 1));
    TEST_ASSERT_ABORT(string_erase(s2, 0, 0));
}

void test_string_find(void) {
    s1 = string_init("There are two needles in this haystack with needles.");
    const ssize_t idx = string_find(s1, "needle");

    const ssize_t expected = 14;

    TEST_ASSERT_EQUAL(expected, idx);
}

void test_string_swap(void) {
    const char *cstr1 = "an example sentence.";
    const char *cstr2 = "an example phrase.";
    const size_t len1 = strlen(cstr1);
    const size_t len2 = strlen(cstr2);

    s1 = string_init(cstr1);
    s2 = string_init(cstr2);

    const size_t cap1 = string_cap(s1);
    const size_t cap2 = string_cap(s2);

    string_swap(s1, s2);

    TEST_ASSERT_EQUAL_STRING(cstr1, string_cstr(s2));
    TEST_ASSERT_EQUAL_STRING(cstr2, string_cstr(s1));
    TEST_ASSERT_EQUAL_size_t(len1, string_len(s2));
    TEST_ASSERT_EQUAL_size_t(len2, string_len(s1));
    TEST_ASSERT_EQUAL_size_t(cap1, string_cap(s2));
    TEST_ASSERT_EQUAL_size_t(cap2, string_cap(s1));
}

void test_string_rfind(void) {
    s1 = string_init("The sixth sick sheik's sixth sheep's sick.");
    const ssize_t idx = string_rfind(s1, "sixth");
    TEST_ASSERT_EQUAL_INT64(23, idx);
}

void test_string_swap_abort(void) {
    s1 = string_new();
    TEST_ASSERT_ABORT(string_swap(NULL, s1));
    TEST_ASSERT_ABORT(string_swap(s1, NULL));
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_string_new);
    RUN_TEST(test_string_init);
    RUN_TEST(test_string_init_abort);
    RUN_TEST(test_string_get);
    RUN_TEST(test_string_get_abort);
    RUN_TEST(test_string_set);
    RUN_TEST(test_string_cstr);
    RUN_TEST(test_string_cstr_abort);
    RUN_TEST(test_string_grow);
    RUN_TEST(test_string_grow_does_not_reduce_cap_when_passed_a_value_smaller_than_the_current_cap);
    RUN_TEST(test_string_set_abort);
    RUN_TEST(test_string_insert);
    RUN_TEST(test_string_find);
    RUN_TEST(test_string_erase_1);
    RUN_TEST(test_string_erase_2);
    RUN_TEST(test_string_erase_3);
    RUN_TEST(test_string_erase_abort);
    RUN_TEST(test_string_rfind);
    RUN_TEST(test_string_swap);
    RUN_TEST(test_string_swap_abort);
    return UNITY_END();
}
