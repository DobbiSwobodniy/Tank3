#include <assert.h>
#include <stdio.h>
#include <stdarg.h>
#include <Uefi.h>

static UINTN mReads[16];
static UINTN mReadCount;

UINT32
MmioRead32 (
  UINTN Address
  )
{
  assert (mReadCount < 16);
  mReads[mReadCount++] = Address;
  return (UINT32)Address;
}

VOID
DebugPrint (
  UINTN ErrorLevel,
  CONST char *Format,
  ...
  )
{
  (void)ErrorLevel;
  (void)Format;
}

EFI_STATUS EFIAPI Tank3UfsProbeDxeEntryPoint (EFI_HANDLE ImageHandle, EFI_SYSTEM_TABLE *SystemTable);

int
main (void)
{
  static const UINTN Offsets[16] = {
    0x00, 0x08, 0x20, 0x24, 0x30, 0x34, 0x50, 0x54,
    0x58, 0x60, 0x70, 0x74, 0x78, 0x80, 0x140, 0x144
  };
  UINTN Index;

  assert (Tank3UfsProbeDxeEntryPoint (NULL, NULL) == EFI_SUCCESS);
  assert (mReadCount == 16);
  for (Index = 0; Index < 16; Index++) {
    assert (mReads[Index] == (UINTN)0x112B0000 + Offsets[Index]);
  }

  puts ("PASS: UFS probe performs only the 16 expected MMIO reads");
  return 0;
}
