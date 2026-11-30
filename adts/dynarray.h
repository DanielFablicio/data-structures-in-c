#ifndef DYN_ARRAY_H
#define DYN_ARRAY_H

#include <stdbool.h>
#include <stddef.h>
#include <sys/types.h>  // ssize_t

typedef int dynarray_elem_t;

typedef struct dynarray_type dynarray_t;

dynarray_t *dynarray_new(void);

dynarray_t *dynarray_with_capacity(size_t cap);

dynarray_t *dynarray_clone(const dynarray_t *a);

void dynarray_delete(dynarray_t *a);

size_t dynarray_len(const dynarray_t *a);

size_t dynarray_cap(const dynarray_t *a);

bool dynarray_empty(const dynarray_t *a);

bool dynarray_reserve(dynarray_t *a, size_t new_cap);

dynarray_elem_t dynarray_get(const dynarray_t *a, size_t idx);

void dynarray_set(dynarray_t *a, size_t idx, dynarray_elem_t value);

dynarray_elem_t dynarray_front(const dynarray_t *a);

dynarray_elem_t dynarray_back(const dynarray_t *a);

bool dynarray_push_back(dynarray_t *a, dynarray_elem_t value);

dynarray_elem_t dynarray_pop_back(dynarray_t *a);

bool dynarray_insert(dynarray_t *a, size_t idx, dynarray_elem_t value);

dynarray_elem_t dynarray_remove(dynarray_t *a, size_t idx);

void dynarray_clear(dynarray_t *a);

ssize_t dynarray_find(const dynarray_t *a, dynarray_elem_t value);

bool dynarray_equals(const dynarray_t *a, const dynarray_t *b);

#endif // DYN_ARRAY_H
