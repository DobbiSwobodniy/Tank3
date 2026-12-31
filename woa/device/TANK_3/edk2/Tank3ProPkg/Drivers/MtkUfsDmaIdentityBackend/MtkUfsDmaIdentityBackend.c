/**
  Guarded identity-DMA backend for the Unihertz Tank 3 Pro MT6895 UFS host.

  The Android 16 DTB describes an identity dma-ranges aperture [0, 64 GiB)
  and no explicit iommus property on the UFS node. That is not proof of the
  runtime SMMU/security configuration. This backend therefore refuses to map
  anything unless PcdMtkUfsIdentityDmaVerified is explicitly enabled by a
  platform build after runtime validation.

  This is not an SMMU driver. Cache maintenance remains the caller's duty.

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

#include <Uefi.h>
#include <Library/BaseLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/PcdLib.h>

#include "MtkUfsDmaIdentityBackend.h"

#define TANK3_UFS_IDENTITY_TOKEN_SIGNATURE  SIGNATURE_32 ('T', '3', 'D', 'M')

typedef struct {
  UINT32                Signature;
  EFI_PHYSICAL_ADDRESS  DeviceAddress;
  UINTN                 Length;
} TANK3_UFS_IDENTITY_TOKEN;

STATIC
EFI_STATUS
EFIAPI
Tank3UfsIdentityMap (
  IN     VOID                  *Context,
  IN     VOID                  *HostAddress,
  IN     UINTN                 Length,
  IN     BOOLEAN               DeviceWrites,
  OUT    EFI_PHYSICAL_ADDRESS *DeviceAddress,
  OUT    VOID                  **MappingToken
  )
{
  EFI_PHYSICAL_ADDRESS      PhysicalAddress;
  TANK3_UFS_IDENTITY_TOKEN  *Token;

  (VOID)Context;
  (VOID)DeviceWrites;

  if ((HostAddress == NULL) || (Length == 0) ||
      (DeviceAddress == NULL) || (MappingToken == NULL))
  {
    return EFI_INVALID_PARAMETER;
  }

  *DeviceAddress = 0;
  *MappingToken  = NULL;

  // Fail closed until identity DMA has been proven on the running platform.
  if (!PcdGetBool (PcdMtkUfsIdentityDmaVerified)) {
    return EFI_UNSUPPORTED;
  }

  // The Tank3Pro DMA allocator returns a page-aligned identity-mapped pointer.
  PhysicalAddress = (EFI_PHYSICAL_ADDRESS)(UINTN)HostAddress;
  if ((PhysicalAddress == 0) ||
      ((PhysicalAddress & (TANK3_UFS_DMA_PAGE_SIZE - 1ULL)) != 0) ||
      ((Length & (TANK3_UFS_DMA_PAGE_SIZE - 1ULL)) != 0) ||
      (PhysicalAddress >= TANK3_UFS_DMA_APERTURE_SIZE) ||
      ((EFI_PHYSICAL_ADDRESS)Length >
       (TANK3_UFS_DMA_APERTURE_SIZE - PhysicalAddress)))
  {
    return EFI_INVALID_PARAMETER;
  }

  Token = AllocatePool (sizeof (*Token));
  if (Token == NULL) {
    return EFI_OUT_OF_RESOURCES;
  }

  Token->Signature     = TANK3_UFS_IDENTITY_TOKEN_SIGNATURE;
  Token->DeviceAddress = PhysicalAddress;
  Token->Length        = Length;

  MemoryFence ();
  *DeviceAddress = PhysicalAddress;
  *MappingToken  = Token;
  return EFI_SUCCESS;
}

STATIC
EFI_STATUS
EFIAPI
Tank3UfsIdentityUnmap (
  IN VOID *Context,
  IN VOID *MappingToken
  )
{
  TANK3_UFS_IDENTITY_TOKEN  *Token;

  (VOID)Context;

  if (MappingToken == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  Token = (TANK3_UFS_IDENTITY_TOKEN *)MappingToken;
  if ((Token->Signature != TANK3_UFS_IDENTITY_TOKEN_SIGNATURE) ||
      (Token->DeviceAddress == 0) || (Token->Length == 0))
  {
    return EFI_DEVICE_ERROR;
  }

  MemoryFence ();
  Token->Signature = 0;
  FreePool (Token);
  return EFI_SUCCESS;
}

EFI_STATUS
EFIAPI
Tank3UfsDmaGetIdentityMappingOps (
  OUT TANK3_UFS_DMA_MAPPING_OPS *Ops
  )
{
  if (Ops == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  Ops->Context = NULL;
  Ops->Map     = NULL;
  Ops->Unmap   = NULL;

  if (!PcdGetBool (PcdMtkUfsIdentityDmaVerified)) {
    return EFI_UNSUPPORTED;
  }

  Ops->Map   = Tank3UfsIdentityMap;
  Ops->Unmap = Tank3UfsIdentityUnmap;
  return EFI_SUCCESS;
}
