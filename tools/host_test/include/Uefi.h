#ifndef HOST_UEFI_H
#define HOST_UEFI_H
#include <stdint.h>
#include <stddef.h>
void *memset(void *s,int c,size_t n); void *memcpy(void *d,const void *s,size_t n);
typedef uint8_t UINT8; typedef uint16_t UINT16; typedef uint32_t UINT32; typedef uint64_t UINT64; typedef size_t UINTN; typedef uint64_t EFI_PHYSICAL_ADDRESS; typedef int EFI_STATUS; typedef int BOOLEAN; typedef void VOID; typedef const char *CONST_CHAR8;
#define EFIAPI
#define IN
#define OUT
#define IN_OUT
#define OPTIONAL
#define CONST const
#define STATIC static
#define TRUE 1
#define FALSE 0
#define BIT0 (1U<<0)
#define BIT1 (1U<<1)
#define BIT2 (1U<<2)
#define BIT3 (1U<<3)
#define BIT4 (1U<<4)
#define BIT5 (1U<<5)
#define BIT6 (1U<<6)
#define BIT7 (1U<<7)
#define BIT8 (1U<<8)
#define BIT9 (1U<<9)
#define BIT10 (1U<<10)
#define MAX_UINT32 UINT32_MAX
#define MAX_UINT64 UINT64_MAX
#define MAX_UINTN SIZE_MAX
#define EFI_SUCCESS 0
#define EFI_INVALID_PARAMETER 2
#define EFI_BAD_BUFFER_SIZE 4
#define EFI_UNSUPPORTED 3
#define EFI_DEVICE_ERROR 7
#define EFI_ERROR(x) ((x)!=EFI_SUCCESS)
#define STATIC_ASSERT(e,m) _Static_assert(e,m)
#define OFFSET_OF(t,m) offsetof(t,m)
#define ZeroMem(p,n) memset((p),0,(n))
#define CopyMem(d,s,n) memcpy((d),(s),(n))
VOID MemoryFence(VOID);
#endif
