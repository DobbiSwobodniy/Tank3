#ifdef UFS_DMA_HOST_TEST
#include <Uefi.h>
#include "Include/MtkUfsDma.h"
#else
#include "MtkUfsDxe.h"
#include "Include/MtkUfsDma.h"
#endif
#include <Library/CacheMaintenanceLib.h>

UINT32
UfsCpuToBe32 (IN UINT32 Value)
{
  return ((Value & 0x000000FFU) << 24) |
         ((Value & 0x0000FF00U) << 8)  |
         ((Value & 0x00FF0000U) >> 8)  |
         ((Value & 0xFF000000U) >> 24);
}

#if !defined (MDE_CPU_LITTLE_ENDIAN)
STATIC UINT16 UfsCpuToBe16 (UINT16 Value) { return (UINT16)((Value << 8) | (Value >> 8)); }
#endif
STATIC UINT16 UfsCpuToLe16 (UINT16 Value)
{
#if defined (MDE_CPU_LITTLE_ENDIAN)
  return Value;
#else
  return UfsCpuToBe16 (Value);
#endif
}
STATIC UINT32 UfsCpuToLe32 (UINT32 Value)
{
#if defined (MDE_CPU_LITTLE_ENDIAN)
  return Value;
#else
  return UfsCpuToBe32 (Value);
#endif
}

EFI_STATUS
UfsBuildCommandDescriptor (
  IN OUT UFS_COMMAND_DESCRIPTOR *Ucd,
  IN UINT64 DataAddress,
  IN UINTN DataLength,
  IN UINT8 Lun,
  IN UINT8 Tag,
  IN CONST UINT8 *Cdb,
  IN UINT8 CdbLength,
  IN BOOLEAN Read
  )
{
  UINTN Index;
  UINTN Entries;
  UINTN Remaining;
  UINT64 Address;
  UINTN Segment;

  if ((Ucd == NULL) || (Cdb == NULL) || (CdbLength == 0) ||
      (CdbLength > sizeof (Ucd->Command.Cdb)) || (Lun > 0x7FU) ||
      (DataLength > (UFS_PRDT_MAX_BYTES * UFS_PRDT_MAX_ENTRIES)) ||
      ((DataLength & 3U) != 0) ||
      ((DataLength != 0) && ((DataAddress == 0) || ((DataAddress & 3U) != 0)))) {
    return EFI_INVALID_PARAMETER;
  }
  if ((DataLength != 0) &&
      ((DataAddress > MAX_UINT64 - (DataLength - 1U)) ||
       (DataAddress >= UFS_DMA_APERTURE_SIZE) ||
       ((UINT64)DataLength > (UFS_DMA_APERTURE_SIZE - DataAddress)))) {
    return EFI_INVALID_PARAMETER;
  }

  ZeroMem (Ucd, sizeof (*Ucd));
  Ucd->Command.Header.TransactionType = 0x01; /* COMMAND */
  /* UPIU data-direction flags must be zero for no-data commands. */
  Ucd->Command.Header.Flags = (UINT8)((DataLength == 0) ? 0 : (Read ? 0x20 : 0x40));
  Ucd->Command.Header.Lun = Lun;
  Ucd->Command.Header.TaskTag = Tag;
  Ucd->Command.ExpectedDataTransferLength = UfsCpuToBe32 ((UINT32)DataLength);
  CopyMem (Ucd->Command.Cdb, Cdb, CdbLength);

  Entries = (DataLength == 0) ? 0 : (DataLength + UFS_PRDT_MAX_BYTES - 1U) / UFS_PRDT_MAX_BYTES;
  Remaining = DataLength;
  Address = DataAddress;
  for (Index = 0; Index < Entries; ++Index) {
    Segment = (Remaining > UFS_PRDT_MAX_BYTES) ? UFS_PRDT_MAX_BYTES : Remaining;
    Ucd->Prdt[Index].DataBaseAddress = UfsCpuToLe32 ((UINT32)Address);
    Ucd->Prdt[Index].DataBaseAddressUpper = UfsCpuToLe32 ((UINT32)(Address >> 32));
    Ucd->Prdt[Index].Reserved = 0;
    Ucd->Prdt[Index].DataByteCount = UfsCpuToLe32 ((UINT32)(Segment - 1U));
    Address += Segment;
    Remaining -= Segment;
  }
  return EFI_SUCCESS;
}

EFI_STATUS
UfsBuildUtrd (
  IN OUT UFS_UTRD *Utrd,
  IN UINT64 UcdAddress,
  IN UINT16 PrdtEntries
  )
{
  if ((Utrd == NULL) || (UcdAddress == 0) || ((UcdAddress & 127U) != 0) ||
      (UcdAddress >= UFS_DMA_APERTURE_SIZE) ||
      ((UINT64)sizeof (UFS_COMMAND_DESCRIPTOR) > (UFS_DMA_APERTURE_SIZE - UcdAddress)) ||
      (PrdtEntries > UFS_PRDT_MAX_ENTRIES)) {
    return EFI_INVALID_PARAMETER;
  }
  ZeroMem (Utrd, sizeof (*Utrd));
  Utrd->UcdBase = UfsCpuToLe32 ((UINT32)UcdAddress);
  Utrd->UcdBaseUpper = UfsCpuToLe32 ((UINT32)(UcdAddress >> 32));
  Utrd->ResponseUpiuOffset = UfsCpuToLe16 (UFS_UCD_RESPONSE_OFFSET / sizeof (UINT32));
  Utrd->ResponseUpiuLength = UfsCpuToLe16 (UFS_UTRD_DW6_RESPONSE_LENGTH);
  Utrd->PrdtOffset = UfsCpuToLe16 (UFS_UCD_PRDT_OFFSET / sizeof (UINT32));
  Utrd->PrdtLength = UfsCpuToLe16 (PrdtEntries);
  return EFI_SUCCESS;
}

EFI_STATUS
UfsDmaSyncForDevice (
  IN VOID *HostAddress,
  IN UINTN Length,
  IN BOOLEAN DeviceWrites
  )
{
  if ((HostAddress == NULL) || (Length == 0) ||
      (Length - 1U > MAX_UINTN - (UINTN)HostAddress)) {
    return EFI_INVALID_PARAMETER;
  }
  if (DeviceWrites) {
    WriteBackInvalidateDataCacheRange (HostAddress, Length);
  } else {
    WriteBackDataCacheRange (HostAddress, Length);
  }
  MemoryFence ();
  return EFI_SUCCESS;
}

EFI_STATUS
UfsDmaSyncForCpu (
  IN VOID *HostAddress,
  IN UINTN Length,
  IN BOOLEAN DeviceWrote
  )
{
  if ((HostAddress == NULL) || (Length == 0) ||
      (Length - 1U > MAX_UINTN - (UINTN)HostAddress)) {
    return EFI_INVALID_PARAMETER;
  }
  if (DeviceWrote) {
    InvalidateDataCacheRange (HostAddress, Length);
  }
  MemoryFence ();
  return EFI_SUCCESS;
}
