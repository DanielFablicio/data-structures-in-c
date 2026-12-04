#include "dynarray_adt.h"
#include <stdlib.h>
#include <assert.h>
#include <string.h>
#include <stdint.h>

#define BASE_CAPACITY 8

struct dynarray_type {
    size_t len;
    size_t cap;
    size_t elem_size;
    uint8_t *buf;
};

static inline void *index_elem(const dynarray_t *a, size_t idx) {
    return &a->buf[idx * a->elem_size];
}

dynarray_t *dynarray_new(size_t elem_size) {
    return dynarray_with_capacity(elem_size, BASE_CAPACITY);
}

dynarray_t *dynarray_with_capacity(size_t elem_size, size_t cap) {
    assert(elem_size > 0);

    if (cap < BASE_CAPACITY)
        cap = BASE_CAPACITY;
    if (cap > SIZE_MAX / elem_size)
        return NULL;

    dynarray_t *a = malloc(sizeof(struct dynarray_type));
    if (a == NULL) goto ERR_ALLOC_DYNARRAY;

    a->buf = malloc(cap * elem_size);
    if (a->buf == NULL) goto ERR_ALLOC_DYNARRAY_BUF;

    a->len = 0;
    a->cap = cap;
    a->elem_size = elem_size;
    return a;

    ERR_ALLOC_DYNARRAY_BUF:
    free(a);
    ERR_ALLOC_DYNARRAY:
    return NULL;
}

dynarray_t *dynarray_clone(const dynarray_t *a) {
    dynarray_t *clone = dynarray_with_capacity(a->elem_size, a->len);
    if (!clone)
        return NULL;

    clone->len = a->len;
    memcpy(clone->buf, a->buf, a->len * a->elem_size);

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

size_t dynarray_elem_size(const dynarray_t *a) {
    return a->elem_size;
}

bool dynarray_empty(const dynarray_t *a) {
    return a->len == 0;
}

bool dynarray_reserve(dynarray_t *a, size_t new_cap) {
    if (new_cap <= a->cap)
        return true;
    if (new_cap > SIZE_MAX / a->elem_size)
        return false;

    const size_t new_buf_sz = a->elem_size * new_cap;
    void *new_buf = realloc(a->buf, new_buf_sz);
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

void dynarray_get(const dynarray_t *a, size_t idx, void *out) {
    assert(idx < a->len);
    memcpy(out, index_elem(a, idx), a->elem_size);
}

void dynarray_set(dynarray_t *a, size_t idx, const void *elem) {
    assert(idx < a->len);
    memcpy(index_elem(a, idx), elem, a->elem_size);
}

void *dynarray_at(dynarray_t *a, size_t idx) {
    assert(idx < a->len);
    return index_elem(a, idx);
}

void dynarray_front(const dynarray_t *a, void *out) {
    assert(a->len > 0);
    memcpy(out, index_elem(a, 0), a->elem_size);
}

void dynarray_back(const dynarray_t *a, void *out) {
    assert(a->len > 0);
    memcpy(out, index_elem(a, a->len - 1), a->elem_size);
}

bool dynarray_push_back(dynarray_t *a, const void *elem) {
    if (!grow_one_more(a))
        return false;

    memcpy(index_elem(a, a->len++), elem, a->elem_size);
    return true;
}

void dynarray_pop_back(dynarray_t *a, void *out) {
    assert(a->len > 0);
    a->len--;
    if (out != NULL)
        memcpy(out, index_elem(a, a->len), a->elem_size);
}

bool dynarray_insert(dynarray_t *a, size_t idx, const void *elem) {
    assert(idx <= a->len);

    if (!grow_one_more(a))
        return false;

    const size_t bytes_moved = (a->len - idx) * a->elem_size;
    memmove(index_elem(a, idx + 1), index_elem(a, idx), bytes_moved);

    memcpy(index_elem(a, idx), elem, a->elem_size);

    a->len++;
    return true;
}

void dynarray_remove(dynarray_t *a, size_t idx, void *out) {
    assert(idx < a->len);

    if (out != NULL)
        memcpy(out, index_elem(a, idx), a->elem_size);

    const size_t bytes_moved = (a->len - idx - 1) * a->elem_size;
    memmove(index_elem(a, idx), index_elem(a, idx + 1), bytes_moved);

    a->len--;
}

void dynarray_clear(dynarray_t *a) {
    a->len = 0;
}

ssize_t dynarray_find(const dynarray_t *a, const void *elem) {
    for (size_t i = 0; i < a->len; i++) {
        if (memcmp(index_elem(a, i), elem, a->elem_size) == 0) {
            return (ssize_t)i;
        }
    }
    return -1;
}

bool dynarray_equals(const dynarray_t *a, const dynarray_t *b) {
    assert(a->elem_size == b->elem_size);
    if (a->len != b->len)
        return false;
    return memcmp(a->buf, b->buf, a->len * a->elem_size) == 0;
}
