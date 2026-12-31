/** @file
  Read-only UFSHCI discovery probe for Unihertz Tank 3 Pro (MT6895).

  IMPORTANT: MT6895 requires the UFS AO/PDN clocks and UFS0 power domain to be
  active before touching UFSHCI MMIO. The PDN gate registers are inaccessible
  while UFS0 is powered off, and a gated ufs_sel/UFSHCI clock can hang the bus.
  Therefore raw HCI reads are disabled by default. Do not enable them until a
  board-specific power/clock provider has positively established the sequence.

  Copyright (c) 2026 Tank3ProWoA contributors.
  Build note: this probe remains GCD-only; no UFS MMIO/clock/reset/DMA access.

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

#include <Uefi.h>

#include <Library/DebugLib.h>
#include <Library/DxeServicesTableLib.h>
#include <Library/UefiDriverEntryPoint.h>

#define TANK3_UFS_HCI_BASE       0x112B0000ULL
#define TANK3_UFS_HCI_LENGTH     0x2300ULL

//
// Keep this zero in generic builds. It may only be changed by the board
// integration after UFS0 power-domain and MT6895 AO/PDN clock sequencing has
// been implemented and verified on hardware.
//
#define TANK3_UFS_HCI_MMIO_PREINITIALIZED  0

STATIC
EFI_STATUS
CheckMmioWindow (
  IN UINT64  Base,
  IN UINT64  Length
  )
{
  EFI_STATUS                       Status;
  EFI_GCD_MEMORY_SPACE_DESCRIPTOR  Descriptor;
  UINT64                           End;
  UINT64                           DescriptorEnd;

  if ((Length == 0) || (Base > MAX_UINT64 - Length)) {
    return EFI_INVALID_PARAMETER;
  }

  End = Base + Length;
  Status = gDS->GetMemorySpaceDescriptor (Base, &Descriptor);
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR, "Tank3UFS: GCD descriptor lookup failed: %r\n", Status));
    return Status;
  }

  if (Descriptor.GcdMemoryType != EfiGcdMemoryTypeMemoryMappedIo) {
    DEBUG ((DEBUG_ERROR, "Tank3UFS: candidate range is not classified as MMIO (type=%u)\n",
      Descriptor.GcdMemoryType));
    return EFI_UNSUPPORTED;
  }

  if (Descriptor.BaseAddress > Base ||
      Descriptor.Length > MAX_UINT64 - Descriptor.BaseAddress) {
    return EFI_COMPROMISED_DATA;
  }

  DescriptorEnd = Descriptor.BaseAddress + Descriptor.Length;
  if (DescriptorEnd < End) {
    DEBUG ((DEBUG_ERROR, "Tank3UFS: GCD descriptor does not cover the full UFSHCI window\n"));
    return EFI_UNSUPPORTED;
  }

  return EFI_SUCCESS;
}

EFI_STATUS
EFIAPI
MtkUfsProbeEntryPoint (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  EFI_STATUS  Status;

  (VOID)ImageHandle;
  (VOID)SystemTable;

  DEBUG ((DEBUG_INFO, "Tank3UFS: MT6895 platform probe starting\n"));
  DEBUG ((DEBUG_INFO, "Tank3UFS: candidate UFSHCI MMIO base=0x%Lx length=0x%Lx\n",
    TANK3_UFS_HCI_BASE, TANK3_UFS_HCI_LENGTH));

  Status = CheckMmioWindow (TANK3_UFS_HCI_BASE, TANK3_UFS_HCI_LENGTH);
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR, "Tank3UFS: GCD MMIO validation failed: %r\n", Status));
    return Status;
  }

#if TANK3_UFS_HCI_MMIO_PREINITIALIZED
  //
  // The actual HCI register read routine will be added only after the
  // platform power/clock provider is present. This guard deliberately
  // prevents a generic DXE module from probing a possibly clock-gated bus.
  //
  DEBUG ((DEBUG_ERROR, "Tank3UFS: unsafe build configuration: MMIO reads have no platform provider\n"));
  return EFI_UNSUPPORTED;
#else
  DEBUG ((DEBUG_WARN, "Tank3UFS: HCI reads deferred; MT6895 UFS0 power domain and AO/PDN clocks are not yet owned by this DXE stack\n"));
  DEBUG ((DEBUG_INFO, "Tank3UFS: no UFS hardware register was read or modified\n"));
  return EFI_NOT_READY;
#endif
}
