#ifndef TEST_MEMORY_ALLOCATION_LIB_H
#define TEST_MEMORY_ALLOCATION_LIB_H
#include <stdlib.h>
static inline void *AllocatePool(size_t n) { return malloc(n); }
static inline void FreePool(void *p) { free(p); }
#endif
