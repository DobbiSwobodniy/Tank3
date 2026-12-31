#ifndef TEST_AARCH64_MEMORY_ALLOCATION_LIB_H
#define TEST_AARCH64_MEMORY_ALLOCATION_LIB_H
#include <Uefi.h>
VOID *AllocatePool(UINTN Size);
VOID FreePool(VOID *Buffer);
#endif
