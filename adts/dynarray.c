#include "dynarray.h"
#include <stdlib.h>
#include <assert.h>
#include <string.h>
#include <stdint.h>

#define BASE_CAPACITY 16

struct dynarray_type {
    size_t len;
    size_t cap;
    dynarray_elem_t *buf;
};

dynarray_t *dynarray_new(void) {
    return dynarray_with_capacity(BASE_CAPACITY);
}

dynarray_t *dynarray_with_capacity(size_t cap) {
    if (cap > SIZE_MAX / sizeof(dynarray_elem_t))
        return NULL;

    if (cap < BASE_CAPACITY) {
        cap = BASE_CAPACITY;
    }

    dynarray_t *a = malloc(sizeof(struct dynarray_type));
    if (a == NULL) goto ERR_ALLOC_DYNARRAY;

    a->buf = malloc(cap * sizeof(dynarray_elem_t));
    if (a->buf == NULL) goto ERR_ALLOC_DYNARRAY_BUF;

    a->len = 0;
    a->cap = cap;
    return a;

    ERR_ALLOC_DYNARRAY_BUF:
    free(a);
    ERR_ALLOC_DYNARRAY:
    return NULL;
}

dynarray_t *dynarray_clone(const dynarray_t *a) {
    dynarray_t *clone = dynarray_with_capacity(a->len);
    if (!clone)
        return NULL;

    clone->len = a->len;
    memcpy(clone->buf, a->buf, a->len * sizeof(dynarray_elem_t));

    return clone;
}

void dynarray_delete(dynarray_t *a) {
    if (a == NULL)
        return;
    free(a->buf);
    free(a);
}

size_t dynarray_len(const dynarray_t *a) {
    return a->len;
}

size_t dynarray_cap(const dynarray_t *a) {
    return a->cap;
}

bool dynarray_empty(const dynarray_t *a) {
    return a->len == 0;
}

bool dynarray_reserve(dynarray_t *a, size_t new_cap) {
    if (new_cap <= a->cap)
        return true;
    if (new_cap > SIZE_MAX / sizeof(dynarray_elem_t))
        return false;

    const size_t new_buf_sz = sizeof(dynarray_elem_t) * new_cap;
    dynarray_elem_t *new_buf = realloc(a->buf, new_buf_sz);
    if (new_buf == NULL)
        return false;

    a->buf = new_buf;
    a->cap = new_cap;
    return true;
}

static bool grow_one_more(dynarray_t *a) {
    if (a->len < a->cap)
        return true; // if already have space, don't reallocate

    size_t new_cap = a->cap + a->cap / 2;
    if (new_cap < a->len + 1)
        new_cap = a->len + 1;

    return dynarray_reserve(a, new_cap);
}

dynarray_elem_t dynarray_get(const dynarray_t *a, size_t idx) {
    assert(idx < a->len);
    return a->buf[idx];
}

void dynarray_set(dynarray_t *a, size_t idx, dynarray_elem_t value) {
    assert(idx < a->len);
    a->buf[idx] = value;
}

dynarray_elem_t dynarray_front(const dynarray_t *a) {
    assert(a->len > 0);
    return a->buf[0];
}

dynarray_elem_t dynarray_back(const dynarray_t *a) {
    assert(a->len > 0);
    return a->buf[a->len - 1];
}

bool dynarray_push_back(dynarray_t *a, dynarray_elem_t value) {
    if (!grow_one_more(a))
        return false;

    a->buf[a->len++] = value;
    return true;
}

dynarray_elem_t dynarray_pop_back(dynarray_t *a) {
    assert(a->len > 0);
    return a->buf[--a->len];
}

bool dynarray_insert(dynarray_t *a, size_t idx, dynarray_elem_t value) {
    assert(idx <= a->len);

    if (!grow_one_more(a))
        return false;

    const size_t bytes_moved = (a->len - idx) * sizeof(dynarray_elem_t);
    memmove(&a->buf[idx + 1], &a->buf[idx], bytes_moved);
    a->buf[idx] = value;
    a->len++;
    return true;
}

dynarray_elem_t dynarray_remove(dynarray_t *a, size_t idx) {
    assert(idx < a->len);

    dynarray_elem_t value = a->buf[idx];
    const size_t bytes_moved = (a->len - idx - 1) * sizeof(dynarray_elem_t);
    memmove(&a->buf[idx], &a->buf[idx + 1], bytes_moved);

    a->len--;
    return value;
}

void dynarray_clear(dynarray_t *a) {
    a->len = 0;
}

ssize_t dynarray_find(const dynarray_t *a, dynarray_elem_t value) {
    for (size_t i = 0; i < a->len; i++) {
        if (a->buf[i] == value) {
            return (ssize_t)i;
        }
    }
    return -1;
}

bool dynarray_equals(const dynarray_t *a, const dynarray_t *b) {
    if (a->len != b->len)
        return false;

    const size_t len = a->len;
    for (size_t i = 0; i < len; i++) {
        if (a->buf[i] != b->buf[i]) {
            return false;
        }
    }
    return true;
}
