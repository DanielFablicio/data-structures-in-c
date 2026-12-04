#include "stack_adt.h"
#include "dynarray_adt.h"
#include <assert.h>
#include <stdlib.h>

#define BASE_CAPACITY 8

struct stack_type {
    size_t len;
    size_t elem_size;
    dynarray_t *items;
};

stack_adt_t *stack_new(size_t elem_size) {
    return stack_with_capacity(elem_size, BASE_CAPACITY);
}

stack_adt_t *stack_with_capacity(size_t elem_size, size_t cap) {
    assert(elem_size > 0);

    stack_adt_t *s = malloc(sizeof(stack_adt_t));
    if (s == NULL)
        return NULL;

    s->items = dynarray_with_capacity(elem_size, cap);
    if (s->items == NULL) {
        free(s);
        return NULL;
    }

    s->len = 0;
    s->elem_size = elem_size;
    return s;
}

void stack_delete(stack_adt_t *s) {
    if (s == NULL)
        return;
    dynarray_delete(s->items);
    free(s);
}

size_t stack_len(const stack_adt_t *s) {
    return s->len;    
}

bool stack_empty(const stack_adt_t *s) {
    return s->len == 0;
}

size_t stack_elem_size(const stack_adt_t *s) {
    return s->elem_size;
}

bool stack_push(stack_adt_t *s, const void *elem) {
    s->len++;
    return dynarray_push_back(s->items, elem);
}

void stack_pop(stack_adt_t *s, void *out) {
    dynarray_pop_back(s->items, out);
    s->len--;
}

void stack_peek(const stack_adt_t *s, void *out) {
    dynarray_back(s->items, out);
}

void stack_clear(stack_adt_t *s) {
    dynarray_clear(s->items);
    s->len = 0;
}
