#ifndef DYNARRAY_ADT_H
#define DYNARRAY_ADT_H

#include <stdbool.h>
#include <stddef.h>
#include <sys/types.h>  // ssize_t

typedef struct dynarray_type dynarray_t;

// Creates an empty array (length 0) of elements of 'elem_size' bytes; pass
// sizeof(T) for an array of T. Asserts elem_size > 0.
// Returns NULL if allocation fails.
dynarray_t *dynarray_new(size_t elem_size);

// Creates an empty array with room for at least 'cap' elements, so pushing up
// to 'cap' elements never reallocates. Asserts elem_size > 0.
// Returns NULL if allocation fails, or if cap * elem_size would overflow.
dynarray_t *dynarray_with_capacity(size_t elem_size, size_t cap);

// Creates an independent copy of 'a' with the same element size and the same
// elements (shallow, see above). Returns NULL if allocation fails. O(n).
dynarray_t *dynarray_clone(const dynarray_t *a);

// Releases the array and its storage. Passing NULL does nothing, like free().
void dynarray_delete(dynarray_t *a);

// ---------------------------------------------------------------------------
// Size and capacity
// ---------------------------------------------------------------------------

// Number of elements currently stored. O(1).
size_t dynarray_len(const dynarray_t *a);

// Number of elements the current storage can hold without reallocating. O(1).
size_t dynarray_cap(const dynarray_t *a);

// Size in bytes of each element, as given at creation. O(1).
size_t dynarray_elem_size(const dynarray_t *a);

// Returns whether the array has no elements (length 0). O(1).
bool dynarray_empty(const dynarray_t *a);

// Ensures capacity >= new_cap. Never shrinks, and never changes the length or
// the elements. Returns false (array unchanged) if allocation fails or if
// new_cap * elem_size would overflow.
// The growth policy (how much extra room to allocate on push_back/insert) is
// an implementation detail; this function guarantees only the capacity asked.
bool dynarray_reserve(dynarray_t *a, size_t new_cap);

// ---------------------------------------------------------------------------
// Element access
// ---------------------------------------------------------------------------

// Copies the element at 'index' into 'out', which must have room for
// elem_size bytes. Asserts index < len. O(1).
void dynarray_get(const dynarray_t *a, size_t index, void *out);

// Overwrites the element at 'index' with the elem_size bytes at 'elem'.
// Asserts index < len. O(1).
void dynarray_set(dynarray_t *a, size_t index, const void *elem);

// Returns a pointer to the element at 'index', inside the array's storage, for
// reading or writing in place without copies. The pointer is aligned for any
// type whose sizeof is elem_size. See POINTER INVALIDATION above.
// Asserts index < len. O(1).
void *dynarray_at(dynarray_t *a, size_t index);

// Copies the first element into 'out' (room for elem_size bytes).
// Asserts the array is not empty. O(1).
void dynarray_front(const dynarray_t *a, void *out);

// Copies the last element into 'out' (room for elem_size bytes).
// Asserts the array is not empty. O(1).
void dynarray_back(const dynarray_t *a, void *out);

// ---------------------------------------------------------------------------
// Modifiers
// ---------------------------------------------------------------------------

// Appends a copy of the elem_size bytes at 'elem'. Amortized O(1).
// Returns false (array unchanged) if allocation fails.
bool dynarray_push_back(dynarray_t *a, const void *elem);

// Removes the last element, copying it into 'out' (room for elem_size bytes),
// or discarding it if 'out' is NULL. Asserts the array is not empty. O(1).
void dynarray_pop_back(dynarray_t *a, void *out);

// Inserts a copy of the elem_size bytes at 'elem' before position 'index',
// shifting the later elements to the right. 'index' may equal len, which
// appends. Asserts index <= len. O(n).
// Returns false (array unchanged) if allocation fails.
bool dynarray_insert(dynarray_t *a, size_t index, const void *elem);

// Removes the element at 'index', shifting the later elements to the left, and
// copies it into 'out' (room for elem_size bytes) or discards it if 'out' is
// NULL. Preserves the order. Asserts index < len. O(n).
void dynarray_remove(dynarray_t *a, size_t index, void *out);

// Sets the length to 0. The capacity is kept. O(1).
void dynarray_clear(dynarray_t *a);

// ---------------------------------------------------------------------------
// Search and comparison
// ---------------------------------------------------------------------------

// Both functions below compare elements byte by byte (memcmp over elem_size
// bytes). That is exactly "equal" for integers, characters and pointers, but
// NOT for types where equal values can have different bytes: structs with
// padding, and floating point (0.0 and -0.0, NaN). For those, loop over
// dynarray_at() and compare the way your type requires.

// Returns the index of the first element equal to the elem_size bytes at
// 'elem', or -1 if there is none. O(n).
ssize_t dynarray_find(const dynarray_t *a, const void *elem);

// Returns whether 'a' and 'b' have the same length and equal elements in the
// same order. Asserts that both have the same element size. O(n).
bool dynarray_equals(const dynarray_t *a, const dynarray_t *b);

#endif // DYN_ARRAY_H
