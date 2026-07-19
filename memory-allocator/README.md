[![Review Assignment Due Date](https://classroom.github.com/assets/deadline-readme-button-22041afd0340ce965d47ae6ef1cefeee28c7c493a6346c4f15d667ab976d596c.svg)](https://classroom.github.com/a/LOjiVLrA)

commands to run:

    +   docker build -t allocator .

    +   docker run allocator ./test_client basic

    +   docker run allocator ./test_client align

    +   docker run allocator ./test_client reuse

    +   docker run allocator ./test_client full

    +   docker run allocator ./test_client coalesce

    +   docker run allocator ./test_client realloc

    +   docker run allocator ./test_client realloc_edge

    +   docker run allocator ./test_client stats

1. documentation of (allocator.cpp)
   - the point of the allocator.cpp is to give out chunks when needed, take resources back they are free, and keep track of what is used vs what is available. becuase for example calling the actual `malloc(100)` function would give 100 bytes to use automatically, whereas this program does it by hand.

4a. all of the _#includes_

    - "allocator.h" | provides the allocator class and it manages allocation, deallocation, initialization, and destruction of memory, allows use of resources in the include/allocator.h

    - <cstring> | needed for memcpy() which is used to copy contents of an old block to a new one when resizing

4b. setting up for allocator.cpp

    -   `static char heap[HEAP_SIZE];`

        ^ this is the entire memory bool, how much bytes the array can hold

    -   `struct Header {
            size_t size;
            bool is_free;
        };`

        ^ a struct used to get how large each block is and if it is available

    - `const size_t HEADER_SIZE = ((sizeof(Header) + 7 ) / 8) * 8;`

        ^ this is used to calculate the size of the header and then round to the nearest multiple of 8

    - `static bool initialized = false;`

        ^ flag so the heap is set up once on the first call of (my_malloc)

4c. my_malloc

    `if (size == 0) return NULL;`

        ^ this is an edge case for if there are no bytes then nothing is returned

    `if (size % 8 != 0) {
        size = size + (8 - (size % 8));
    }`

        ^ rounds the nearest size up to the nearest multiple of 8

    `if (current->is_free && current->size >= size) {...}`

        ^ makes sure one is found that is big enough

    `if (current->size >= size + HEADER_SIZE + 8) {
        Header *next = (Header*)((char*)current + HEADER_SIZE + size);
        next->size = current->size - size - HEADER_SIZE;
        next->is_free = true;
        current->size = size;
    }`

        ^ if the block is free and is bigger than is what is needed, it is split, and is only taken out exactly what is needed, without this blocks would run out quickly.

4d. my_free

    `if (ptr == NULL) return;`

        ^ the assignment requires my_free(NULL) to be a safe no-op. dont crash on it.

    `Header *header = (Header*)((char*)ptr - HEADER_SIZE);
    header->is_free = true;`

        ^ when the pointer is gotten, it goes back by `HEADER_SIZE` and it is flipped to true

    `  Header *current = (Header*)heap;
    while ((char*)current < heap + HEAP_SIZE) {
        Header *next = (Header*)((char*)current + HEADER_SIZE + current->size);
        if (current->is_free && (char*)next < heap + HEAP_SIZE && next->is_free) {
            current->size = current->size + HEADER_SIZE + next->size;
        } else {
            current = next;
        }
    }`
        ^ this is the coalescing pass. after flipping a block to free, a full walk through the heap happens to merge any adjacent free blocks. if the current block and the next block are both free, they get combined into one. the next block's header space gets absorbed into the current block's usable size.

        without this, there is fragmentation which is lots of small free blocks that individually cant satisfy a larger request even though together they have enough space.

        the key detail is the else, so when a merge happens you stay on the same block and check again because the newly merged block might be adjacent to another free block.

4e. my_realloc

    `if (ptr == NULL) return my_malloc(size);`

        ^ if no pointer is given, behaves exactly like my_malloc

    `  if (size == 0) {
        my_free(ptr);
        return NULL;
    }`
        ^ if size is zero, behaves exactly like my_free and returns nothing

    `Header *old_header = (Header*)((char*)ptr - HEADER_SIZE);
    size_t old_size = old_header->size;

    void *new_ptr = my_malloc(size);
    if (new_ptr == NULL) return NULL;

    size_t copy_size = (old_size < size) ? old_size : size;
    memcpy(new_ptr, ptr, copy_size);

    my_free(ptr);
    return new_ptr;`
        ^ the normal case, step back from the pointer to get the old header and read how big the old block was. allocate a fresh block at the new size and copy the old contents into it with memcpy, but only up to the lesser of old and new size so you never read past either block, and free the old block and return the new pointer

4f. my_heap_stats

    `while ((char*)current < heap + HEAP_SIZE) {
        if (current->is_free) {
            free_blocks++;
            free_bytes += current->size;
        } else {
            allocated_blocks++;
            allocated_bytes += current->size;
        }
        current = (Header*)((char*)current + HEADER_SIZE + current->size);
    }`
        ^ walks the entire heap and counts every block. for each block it checks the is_free flag and increments the right counters... current->size gives the actual usable bytes for that block, not including the header

        then prints a full snapshot to stdout including total heap size, allocated blocks, free blocks, allocated bytes, and free bytes
