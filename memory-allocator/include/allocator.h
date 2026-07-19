// allocator.h
// PROVIDED FILE - DO NOT MODIFY
//
// This header defines the interface your allocator must implement and the
// heap size constant. Implement these functions in src/allocator.cpp.

#ifndef ALLOCATOR_H
#define ALLOCATOR_H

#include <cstddef>

// Total size of the static heap your allocator manages, in bytes.
#define HEAP_SIZE 65536

// Allocates at least `size` bytes from the heap.
// Returns a pointer to the usable memory, aligned to at least 8 bytes.
// Returns NULL if the request cannot be satisfied.
void* my_malloc(size_t size);

// Releases a block previously returned by my_malloc.
// Does nothing if ptr is NULL.
void my_free(void* ptr);

// Resizes a previously allocated block, preserving contents up to the
// lesser of the old and new sizes.
// If ptr is NULL, behaves like my_malloc(size).
// If size is zero, behaves like my_free(ptr) and returns NULL.
void* my_realloc(void* ptr, size_t size);

// Prints a snapshot of heap utilization to stdout.
void my_heap_stats();

#endif // ALLOCATOR_H
