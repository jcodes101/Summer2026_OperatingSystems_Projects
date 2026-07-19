// 4a.
#include "allocator.h"
#include <cstring>
#include <iostream>
using namespace std;


// 4b.
static char heap[HEAP_SIZE];

struct Header {
    size_t size;
    bool is_free;
};

const size_t HEADER_SIZE = ((sizeof(Header) + 7 ) / 8) * 8;

static bool initialized = false;


// 4c.
void *my_malloc(size_t size) {

    
    if (size == 0) return NULL;

    if (size % 8 != 0) {
        size = size + (8 - (size % 8));
    }
    
    if(!initialized) {
        Header *first = (Header*)heap;
        first->size = HEAP_SIZE - HEADER_SIZE;
        first->is_free = true;
        initialized = true;
    }

    Header *current = (Header*)heap;

    while((char*)current < heap + HEAP_SIZE) {
  
        // this only slpits if there is room for another header and at least 8 bytes
        if (current->is_free && current->size >= size) {

            if (current->size >= size + HEADER_SIZE + 8) {

                Header *next = (Header*)((char*)current + HEADER_SIZE + size);
                next->size = current->size - size - HEADER_SIZE;
                next->is_free = true;
                current->size = size;
            }

            current->is_free = false;
            return (char*)current + HEADER_SIZE;
        }

        current = (Header*)((char*)current + HEADER_SIZE + current->size);
    }
    return NULL;  
}


// 4d.
void my_free(void *ptr) {

    if (ptr == NULL) return;

    Header *header = (Header*)((char*)ptr - HEADER_SIZE);
    header->is_free = true;

    Header *current = (Header*)heap;
    while ((char*)current < heap + HEAP_SIZE) {

        Header* next = (Header*)((char*)current + HEADER_SIZE + current->size);

        if (current->is_free && (char*)next < heap + HEAP_SIZE && next->is_free) {
            current->size = current->size + HEADER_SIZE + next->size;
        } else {
            current = next;
        }
    }
}

// 4e.
void *my_realloc(void *ptr, size_t size) {
    
    if (ptr == NULL) return my_malloc(size);

    if (size == 0) {
        my_free(ptr);
        return NULL;
    }

    Header *old_header = (Header*)((char*)ptr - HEADER_SIZE);
    size_t old_size = old_header->size;

    void *new_ptr = my_malloc(size);
    if (new_ptr == NULL) return NULL;

    size_t copy_size = (old_size < size) ? old_size : size;
    memcpy(new_ptr, ptr, copy_size);

    my_free(ptr);

    return new_ptr;
}


// 4f.
void my_heap_stats() {

    int allocated_blocks = 0;
    int free_blocks = 0;
    size_t allocated_bytes = 0;
    size_t free_bytes = 0;

    Header *current = (Header*)heap;
    while((char*)current < heap + HEAP_SIZE) {

        if (current->is_free) {
            free_blocks++;
            free_bytes += current->size;
        } else {
            allocated_blocks++;
            allocated_bytes += current->size;
        }

        current = (Header*)((char*)current + HEADER_SIZE + current->size);
    }

    cout << "HEAP STATS" << endl;
    cout << "   - Total Heap Size:    " << HEAP_SIZE << " bytes" << endl;
    cout << "   - Allocated Blocks:   " << allocated_blocks << endl;
    cout << "   - Free Blocks:        " << free_blocks << endl;
    cout << "   - Allocated Bytes:    " << allocated_bytes << endl;
    cout << "   - Free Bytes:         " << free_bytes << endl;

}
