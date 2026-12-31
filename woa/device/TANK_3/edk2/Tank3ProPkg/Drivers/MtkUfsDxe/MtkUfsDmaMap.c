#include <Uefi.h>
#include "Include/MtkUfsDma.h"
/**
  Map a page-isolated allocation through an explicitly supplied platform DMA
  mapper. No mapper is provided for Tank 3 Pro yet; callers must not fabricate
  a bus address from EFI_PHYSICAL_ADDRESS.
**/
EFI_STATUS
UfsDmaMapBuffer (
  IN OUT UFS_DMA_BUFFER *Buffer,
  IN CONST UFS_DMA_MAPPING_OPS *Ops,
  IN BOOLEAN DeviceWrites
  )
{
  EFI_STATUS Status;
  EFI_PHYSICAL_ADDRESS DeviceAddress;
  VOID *Token;
  if ((Buffer == NULL) || (Ops == NULL) || (Ops->Map == NULL) ||
      (Ops->Unmap == NULL) || (Buffer->Host == NULL) ||
      (Buffer->Pages == 0) || (Buffer->AllocationSize == 0) || Buffer->Mapped) {
    return EFI_INVALID_PARAMETER;
  }
  DeviceAddress = 0;
  Token = NULL;
  Status = Ops->Map (Ops->Context, Buffer->Host, Buffer->AllocationSize,
                     DeviceWrites, &DeviceAddress, &Token);
  if (EFI_ERROR (Status)) {
    return Status;
  }
  /* Mapping must cover the whole page allocation, remain page aligned, and
     fit completely inside the DTB-derived aperture. */
  if ((DeviceAddress == 0) ||
      ((DeviceAddress & (UFS_DMA_PAGE_SIZE - 1U)) != 0) ||
      (DeviceAddress >= UFS_DMA_APERTURE_SIZE) ||
      ((EFI_PHYSICAL_ADDRESS)Buffer->AllocationSize >
       (UFS_DMA_APERTURE_SIZE - DeviceAddress))) {
    Status = Ops->Unmap (Ops->Context, Token);
    if (EFI_ERROR (Status)) {
      /* Retain enough state to retry cleanup; never lose a live mapping token. */
      Buffer->Mapped = TRUE;
      Buffer->MappingToken = Token;
      Buffer->MappingContext = Ops->Context;
      Buffer->Unmap = Ops->Unmap;
    }
    return EFI_DEVICE_ERROR;
  }
  Buffer->DeviceAddress = DeviceAddress;
  Buffer->DeviceAddressValid = TRUE;
  Buffer->Mapped = TRUE;
  Buffer->MappingToken = Token;
  Buffer->MappingContext = Ops->Context;
  Buffer->Unmap = Ops->Unmap;
  return EFI_SUCCESS;
}
EFI_STATUS
UfsDmaUnmapBuffer (
  IN OUT UFS_DMA_BUFFER *Buffer
  )
{
  EFI_STATUS Status;
  if ((Buffer == NULL) || !Buffer->Mapped || (Buffer->Unmap == NULL)) {
    return EFI_INVALID_PARAMETER;
  }
  Status = Buffer->Unmap (Buffer->MappingContext, Buffer->MappingToken);
  if (!EFI_ERROR (Status)) {
    Buffer->DeviceAddress = 0;
    Buffer->DeviceAddressValid = FALSE;
    Buffer->Mapped = FALSE;
    Buffer->MappingToken = NULL;
    Buffer->MappingContext = NULL;
    Buffer->Unmap = NULL;
  }
  return Status;
}
