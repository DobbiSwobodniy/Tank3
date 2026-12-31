#ifndef HOST_CACHE_MAINTENANCE_LIB_H
#define HOST_CACHE_MAINTENANCE_LIB_H
#include <Uefi.h>
VOID *WriteBackDataCacheRange(IN VOID *Address, IN UINTN Length);
VOID *WriteBackInvalidateDataCacheRange(IN VOID *Address, IN UINTN Length);
VOID *InvalidateDataCacheRange(IN VOID *Address, IN UINTN Length);
#endif
