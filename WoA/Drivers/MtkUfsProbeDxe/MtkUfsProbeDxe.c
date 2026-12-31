/** @file
  Read-only UFSHCI discovery probe for Unihertz Tank 3 Pro (MT6895).

  This is deliberately a diagnostic first stage. It does not change clocks,
  reset lines, power domains, HCE, link state, or DMA state. It only reads
  registers after the platform GCD database confirms the MMIO window.

  Copyright (c) 2026 Tank3ProWoA contributors.
  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

#include <Uefi.h>

#include <Library/DebugLib.h>
#include <Library/DxeServicesTableLib.h>
#include <Library/IoLib.h>
#include <Library/UefiDriverEntryPoint.h>

#define TANK3_UFS_HCI_BASE       0x112B0000ULL
#define TANK3_UFS_HCI_LENGTH     0x2300ULL

#define UFS_REG_CAP              0x0000
#define UFS_REG_VER              0x0008
#define UFS_REG_HCS              0x0030
#define UFS_REG_HCE              0x0034

// MediaTek vendor extension documented by the upstream MTK UFS host driver.
#define UFS_REG_MTK_IP_VERSION   0x2240

STATIC
EFI_STATUS
CheckMmioWindow (
  IN UINT64  Base,
  IN UINT64  Length
  )
{
  EFI_STATUS                  Status;
  EFI_GCD_MEMORY_SPACE_DESCRIPTOR  Descriptor;
  UINT64                      End;
  UINT64                      DescriptorEnd;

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
    DEBUG ((DEBUG_ERROR, "Tank3UFS: UFS range is not classified as MMIO (type=%u)\n",
      Descriptor.GcdMemoryType));
    return EFI_UNSUPPORTED;
  }

  if (Descriptor.BaseAddress > Base ||
      Descriptor.Length > MAX_UINT64 - Descriptor.BaseAddress) {
    return EFI_COMPROMISED_DATA;
  }

  DescriptorEnd = Descriptor.BaseAddress + Descriptor.Length;
  if (DescriptorEnd < End) {
    DEBUG ((DEBUG_ERROR, "Tank3UFS: GCD MMIO descriptor does not cover the full UFS window\n"));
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
  UINT32      Cap;
  UINT32      Version;
  UINT32      HostControllerStatus;
  UINT32      HostControllerEnable;
  UINT32      MtkIpVersion;

  (VOID)ImageHandle;
  (VOID)SystemTable;

  DEBUG ((DEBUG_INFO, "Tank3UFS: MT6895 read-only UFS probe starting\n"));
  DEBUG ((DEBUG_INFO, "Tank3UFS: candidate MMIO base=0x%Lx length=0x%Lx\n",
    TANK3_UFS_HCI_BASE, TANK3_UFS_HCI_LENGTH));

  Status = CheckMmioWindow (TANK3_UFS_HCI_BASE, TANK3_UFS_HCI_LENGTH);
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR, "Tank3UFS: refusing MMIO access: %r\n", Status));
    return Status;
  }

  Cap                    = MmioRead32 ((UINTN)(TANK3_UFS_HCI_BASE + UFS_REG_CAP));
  Version                = MmioRead32 ((UINTN)(TANK3_UFS_HCI_BASE + UFS_REG_VER));
  HostControllerStatus   = MmioRead32 ((UINTN)(TANK3_UFS_HCI_BASE + UFS_REG_HCS));
  HostControllerEnable   = MmioRead32 ((UINTN)(TANK3_UFS_HCI_BASE + UFS_REG_HCE));
  MtkIpVersion           = MmioRead32 ((UINTN)(TANK3_UFS_HCI_BASE + UFS_REG_MTK_IP_VERSION));

  DEBUG ((DEBUG_INFO, "Tank3UFS: CAP=0x%08x VER=0x%08x HCS=0x%08x HCE=0x%08x MTK_IP_VER=0x%08x\n",
    Cap, Version, HostControllerStatus, HostControllerEnable, MtkIpVersion));

  if ((Cap == 0xFFFFFFFF) || (Version == 0xFFFFFFFF) ||
      (HostControllerStatus == 0xFFFFFFFF) || (HostControllerEnable == 0xFFFFFFFF)) {
    DEBUG ((DEBUG_ERROR, "Tank3UFS: all-ones HCI read; controller may be unpowered or address is wrong\n"));
    return EFI_DEVICE_ERROR;
  }

  if ((Cap == 0) && (Version == 0) && (MtkIpVersion == 0)) {
    DEBUG ((DEBUG_ERROR, "Tank3UFS: zeroed HCI window; refusing to infer a live controller\n"));
    return EFI_DEVICE_ERROR;
  }

  DEBUG ((DEBUG_INFO, "Tank3UFS: probe complete; no hardware state was modified\n"));
  return EFI_SUCCESS;
}
