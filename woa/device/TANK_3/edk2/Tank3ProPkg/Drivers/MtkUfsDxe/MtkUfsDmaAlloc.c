#include "MtkUfsDxe.h"
#include "Include/MtkUfsDma.h"
/**
  Allocate page-backed memory below the DTB-derived DMA aperture.
  IMPORTANT: This only constrains the EFI physical allocation. It does NOT
  establish that the UFS controller sees the same bus address, nor does it
  establish cache-line isolation beyond page alignment. DeviceAddressValid
  therefore remains FALSE and the caller must not submit this buffer to UFS.
**/
EFI_STATUS
UfsDmaAllocateBuffer (
  IN UINTN Size,
  IN UINTN Alignment,
  OUT UFS_DMA_BUFFER *Buffer
  )
{
  EFI_STATUS Status;
  EFI_PHYSICAL_ADDRESS Address;
  UINTN Pages;
  UINTN AllocationSize;
  if ((Buffer == NULL) || (Size == 0) ||
      ((Alignment != 0) && ((Alignment & (Alignment - 1U)) != 0)) ||
      (Alignment > UFS_DMA_PAGE_SIZE)) {
    return EFI_INVALID_PARAMETER;
  }
  ZeroMem (Buffer, sizeof (*Buffer));
  if (Size > (MAX_UINTN - (UFS_DMA_PAGE_SIZE - 1U))) {
    return EFI_BAD_BUFFER_SIZE;
  }
  Pages = (Size + UFS_DMA_PAGE_SIZE - 1U) / UFS_DMA_PAGE_SIZE;
  if (Pages > (MAX_UINTN / UFS_DMA_PAGE_SIZE)) {
    return EFI_BAD_BUFFER_SIZE;
  }
  AllocationSize = Pages * UFS_DMA_PAGE_SIZE;
  Address = (EFI_PHYSICAL_ADDRESS)(UFS_DMA_APERTURE_SIZE - 1U);
  Status = gBS->AllocatePages (AllocateMaxAddress, EfiBootServicesData, Pages, &Address);
  if (EFI_ERROR (Status)) {
    return Status;
  }
  if ((Address == 0) || ((Address & (UFS_DMA_PAGE_SIZE - 1U)) != 0) ||
      (Address >= UFS_DMA_APERTURE_SIZE) ||
      ((EFI_PHYSICAL_ADDRESS)AllocationSize > (UFS_DMA_APERTURE_SIZE - Address)) ||
      ((Alignment != 0) && ((Address & (Alignment - 1U)) != 0))) {
    gBS->FreePages (Address, Pages);
    return EFI_DEVICE_ERROR;
  }
  Buffer->Base = Address;
  Buffer->DeviceAddress = 0;
  Buffer->Size = Size;
  Buffer->AllocationSize = AllocationSize;
  Buffer->Pages = Pages;
  Buffer->Host = (VOID *)(UINTN)Address;
  Buffer->DeviceAddressValid = FALSE;
  return EFI_SUCCESS;
}
EFI_STATUS
UfsDmaFreeBuffer (
  IN OUT UFS_DMA_BUFFER *Buffer
  )
{
  EFI_STATUS Status;
  if ((Buffer == NULL) || (Buffer->Pages == 0) || (Buffer->Base == 0) ||
      (Buffer->Host == NULL) || Buffer->Mapped) {
    return EFI_INVALID_PARAMETER;
  }
  Status = gBS->FreePages (Buffer->Base, Buffer->Pages);
  if (!EFI_ERROR (Status)) {
    ZeroMem (Buffer, sizeof (*Buffer));
  }
  return Status;
}
