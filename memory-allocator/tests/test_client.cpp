// test_client.cpp
// PROVIDED FILE - DO NOT MODIFY
//
// Exercises the student's allocator. Takes one argument selecting which
// test category to run. Exits 0 if all checks in that category pass,
// nonzero otherwise.
//
// Usage: ./test_client <basic|align|reuse|full|coalesce|realloc|realloc_edge|stats>

#include "allocator.h"
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <string>

static int failures = 0;

#define CHECK(cond, msg)                                  \
    do {                                                  \
        if (!(cond)) {                                    \
            fprintf(stderr, "FAIL: %s\n", msg);           \
            failures++;                                   \
        }                                                 \
    } while (0)


// Basic allocation: a request returns a non-NULL, writable pointer.
static void test_basic() {
    void* a = my_malloc(100);
    CHECK(a != NULL, "my_malloc(100) returned NULL");
    if (a) {
        memset(a, 0xAB, 100);
        unsigned char* bytes = (unsigned char*)a;
        CHECK(bytes[0] == 0xAB && bytes[99] == 0xAB, "written bytes did not persist");
    }
}

// Alignment: every returned pointer is aligned to at least 8 bytes.
static void test_align() {
    void* a = my_malloc(1);
    void* b = my_malloc(17);
    void* c = my_malloc(33);
    CHECK(a != NULL && b != NULL && c != NULL, "allocation returned NULL");
    CHECK(((uintptr_t)a % 8) == 0, "pointer a not 8-byte aligned");
    CHECK(((uintptr_t)b % 8) == 0, "pointer b not 8-byte aligned");
    CHECK(((uintptr_t)c % 8) == 0, "pointer c not 8-byte aligned");
}

// Reuse: freed memory is available to satisfy a later request.
static void test_reuse() {
    void* a = my_malloc(200);
    CHECK(a != NULL, "first allocation failed");
    my_free(a);
    void* b = my_malloc(200);
    CHECK(b != NULL, "allocation after free failed - memory not reused");
    // my_free(NULL) must be a safe no-op
    my_free(NULL);
}

// Full: requests that exceed the heap return NULL rather than crashing.
static void test_full() {
    void* big = my_malloc(HEAP_SIZE * 2);
    CHECK(big == NULL, "oversized request should return NULL");
    // a zero-size or normal request afterward should still behave
    void* ok = my_malloc(8);
    CHECK(ok != NULL, "normal allocation after oversized request failed");
}

// Coalescing: freeing adjacent blocks merges them so a large request
// can be satisfied from the combined free space.
static void test_coalesce() {
    // Fill a large fraction of the heap with small blocks
    void* a = my_malloc(8000);
    void* b = my_malloc(8000);
    void* c = my_malloc(8000);
    CHECK(a && b && c, "initial allocations failed");
    // Free all three - if adjacent, they should coalesce into one large block
    my_free(a);
    my_free(b);
    my_free(c);
    // A request larger than any single block but smaller than the sum
    // should now succeed only if coalescing occurred
    void* big = my_malloc(20000);
    CHECK(big != NULL, "large allocation failed - blocks did not coalesce");
}

// Realloc: resizing preserves contents up to the smaller size.
static void test_realloc() {
    char* a = (char*)my_malloc(50);
    CHECK(a != NULL, "initial allocation failed");
    if (a) {
        for (int i = 0; i < 50; i++) a[i] = (char)(i + 1);
        char* b = (char*)my_realloc(a, 200);
        CHECK(b != NULL, "realloc to larger size failed");
        if (b) {
            int preserved = 1;
            for (int i = 0; i < 50; i++) {
                if (b[i] != (char)(i + 1)) { preserved = 0; break; }
            }
            CHECK(preserved, "realloc did not preserve contents");
        }
    }
}

// Realloc edge cases: NULL pointer behaves like malloc, zero size like free.
static void test_realloc_edge() {
    void* a = my_realloc(NULL, 64);
    CHECK(a != NULL, "realloc(NULL, 64) should behave like malloc");
    void* b = my_realloc(a, 0);
    CHECK(b == NULL, "realloc(ptr, 0) should free and return NULL");
}

// Stats: my_heap_stats prints the required fields to stdout.
static void test_stats() {
    void* a = my_malloc(100);
    (void)a;
    // Output is checked by the grader via grep; here we just confirm
    // the call does not crash.
    my_heap_stats();
    CHECK(true, "heap_stats ran");
}


int main(int argc, char** argv) {
    if (argc < 2) {
        fprintf(stderr, "usage: %s <category>\n", argv[0]);
        return 2;
    }
    std::string cat = argv[1];

    if (cat == "basic")             test_basic();
    else if (cat == "align")        test_align();
    else if (cat == "reuse")        test_reuse();
    else if (cat == "full")         test_full();
    else if (cat == "coalesce")     test_coalesce();
    else if (cat == "realloc")      test_realloc();
    else if (cat == "realloc_edge") test_realloc_edge();
    else if (cat == "stats")        test_stats();
    else {
        fprintf(stderr, "unknown category: %s\n", cat.c_str());
        return 2;
    }

    if (failures == 0) {
        printf("PASS: %s\n", cat.c_str());
        return 0;
    }
    fprintf(stderr, "%d check(s) failed in %s\n", failures, cat.c_str());
    return 1;
}
