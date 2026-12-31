#include <stdio.h>
#include <string.h>
#include "Include/MtkUfsDma.h"
static EFI_STATUS MapOk(VOID *Ctx, VOID *Host, UINTN Len, BOOLEAN Writes, EFI_PHYSICAL_ADDRESS *Addr, VOID **Token) {
  (void)Ctx; (void)Host; (void)Len; (void)Writes; *Addr=0x20000000ULL; *Token=(VOID *)0x1234; return EFI_SUCCESS;
}
static EFI_STATUS MapBad(VOID *Ctx, VOID *Host, UINTN Len, BOOLEAN Writes, EFI_PHYSICAL_ADDRESS *Addr, VOID **Token) {
  (void)Ctx; (void)Host; (void)Len; (void)Writes; *Addr=UFS_DMA_APERTURE_SIZE; *Token=(VOID *)0x5678; return EFI_SUCCESS;
}
static UINTN UnmapCalls;
static EFI_STATUS UnmapOk(VOID *Ctx, VOID *Token) {
  (void)Ctx; ++UnmapCalls; return (Token==(VOID *)0x1234 || Token==(VOID *)0x5678)?EFI_SUCCESS:EFI_DEVICE_ERROR;
}
#define CHECK(x) do { if (!(x)) { puts("FAIL: " #x); return 1; } } while (0)
int main(void) {
  UFS_DMA_BUFFER b; UFS_DMA_MAPPING_OPS ops;
  memset(&b,0,sizeof(b)); memset(&ops,0,sizeof(ops));
  b.Host=(VOID *)0x100000; b.Pages=1; b.AllocationSize=4096; b.Size=3000;
  ops.Map=MapOk; ops.Unmap=UnmapOk;
  CHECK(UfsDmaMapBuffer(&b,&ops,TRUE)==EFI_SUCCESS);
  CHECK(b.Mapped && b.DeviceAddressValid && b.DeviceAddress==0x20000000ULL);
  CHECK(UfsDmaMapBuffer(&b,&ops,TRUE)==EFI_INVALID_PARAMETER);
  CHECK(UfsDmaUnmapBuffer(&b)==EFI_SUCCESS);
  CHECK(!b.Mapped && !b.DeviceAddressValid && b.DeviceAddress==0);
  ops.Map=MapBad;
  CHECK(UfsDmaMapBuffer(&b,&ops,FALSE)==EFI_DEVICE_ERROR);
  CHECK(!b.Mapped && !b.DeviceAddressValid);
  CHECK(UnmapCalls==2);
  puts("PASS: DMA mapping contract tests"); return 0;
}
