#ifndef STACK_ADT_H
#define STACK_ADT_H

#include <stdbool.h>
#include <stddef.h>

typedef struct stack_type stack_adt_t;

// Creates an empty stack of elements of 'elem_size' bytes; pass sizeof(T) for
// a stack of T. Asserts elem_size > 0.
// Returns NULL if allocation fails.
stack_adt_t *stack_new(size_t elem_size);

// Creates an empty stack with room for at least 'cap' elements, so pushing up
// to 'cap' elements never reallocates. Asserts elem_size > 0.
// Returns NULL if allocation fails, or if cap * elem_size would overflow.
stack_adt_t *stack_with_capacity(size_t elem_size, size_t cap);

// Releases the stack and its storage. Passing NULL does nothing, like free().
void stack_delete(stack_adt_t *s);

// Number of elements currently stored. O(1).
size_t stack_len(const stack_adt_t *s);

// Returns whether the stack has no elements. O(1).
bool stack_empty(const stack_adt_t *s);

// Size in bytes of each element, as given at creation. O(1).
size_t stack_elem_size(const stack_adt_t *s);

// Puts a copy of the elem_size bytes at 'elem' on top of the stack.
// Amortized O(1). Returns false (stack unchanged) if allocation fails.
bool stack_push(stack_adt_t *s, const void *elem);

// Removes the top element, copying it into 'out' (room for elem_size bytes),
// or discarding it if 'out' is NULL. Asserts the stack is not empty. O(1).
void stack_pop(stack_adt_t *s, void *out);

// Copies the top element into 'out' (room for elem_size bytes) without
// removing it. Asserts the stack is not empty. O(1).
void stack_peek(const stack_adt_t *s, void *out);

// Removes all elements. The capacity is kept. O(1).
void stack_clear(stack_adt_t *s);

#endif
