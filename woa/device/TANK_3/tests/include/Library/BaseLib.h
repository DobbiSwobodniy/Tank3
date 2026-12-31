#ifndef TEST_BASE_LIB_H
#define TEST_BASE_LIB_H
#include <stdatomic.h>
static inline void MemoryFence(void) { atomic_thread_fence(memory_order_seq_cst); }
#endif
