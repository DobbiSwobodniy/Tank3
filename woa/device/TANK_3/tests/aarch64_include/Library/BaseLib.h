#ifndef TEST_AARCH64_BASE_LIB_H
#define TEST_AARCH64_BASE_LIB_H
static inline void MemoryFence(void) { __atomic_thread_fence(__ATOMIC_SEQ_CST); }
#endif
