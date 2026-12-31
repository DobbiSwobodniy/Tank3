#include <Uefi.h>
#include <Library/UefiLib.h>
#include <Library/DebugLib.h>
#include <Library/MmioLib.h>
#include <Library/PcdLib.h>
#include <Library/BaseLib.h>
#include "../../Include/MtkUfsRegs.h"
#define UFSHCI_VER_MAJOR(v)  (((v) >> 8) & 0xFFU)
#define UFSHCI_VER_MINOR(v)  ((v) & 0xFFU)
/**
  Read-only Stage-0 UFSHCI diagnostic for Tank 3 Pro.
  This module deliberately does NOT write controller or vendor-wrapper
  registers, enable clocks/resets/regulators/PHY/HCE, allocate DMA queues,
  issue UIC/Query/SCSI commands, or publish UFS/Block-I/O protocols.
  Zero PCD defaults keep the probe inert until exact Android 16 DTB evidence
  is explicitly enabled by the platform integrator.
**/
EFI_STATUS
EFIAPI
MtkUfsProbeEntryPoint (
  IN EFI_HANDLE ImageHandle,
  IN EFI_SYSTEM_TABLE *SystemTable
  )
{
  UINT64 Base;
  UINT32 Size, Cap, Version, Hce, Hcs, Nutrs, Nutmrs, Is, Ie;
  Base = PcdGet64 (PcdMtkUfsHcBase);
  Size = PcdGet32 (PcdMtkUfsHcSize);
  if ((Base == 0) || (Size == 0)) {
    DEBUG ((DEBUG_WARN, "Tank3 UFS: probe safely disabled; MMIO PCDs are zero.\n"));
    return EFI_UNSUPPORTED;
  }
  if (((Base & 0x3U) != 0) || (Size < UFSHCI_MIN_MMIO_SIZE)) {
    DEBUG ((DEBUG_ERROR, "Tank3 UFS: invalid MMIO window base=0x%lx size=0x%x\n", Base, Size));
    return EFI_INVALID_PARAMETER;
  }
  if ((Base + Size) < Base) {
    DEBUG ((DEBUG_ERROR, "Tank3 UFS: MMIO range overflow.\n"));
    return EFI_INVALID_PARAMETER;
  }
  Cap = MmioRead32 ((UINTN)(Base + UFSHCI_REG_CAP));
  Version = MmioRead32 ((UINTN)(Base + UFSHCI_REG_VER));
  Hcs = MmioRead32 ((UINTN)(Base + UFSHCI_REG_HCS));
  Hce = MmioRead32 ((UINTN)(Base + UFSHCI_REG_HCE));
  Is = MmioRead32 ((UINTN)(Base + UFSHCI_REG_IS));
  Ie = MmioRead32 ((UINTN)(Base + UFSHCI_REG_IE));
  Nutrs = (Cap & UFSHCI_CAP_NUTRS_MASK) + 1U;
  Nutmrs = ((Cap & UFSHCI_CAP_NUTMRS_MASK) >> UFSHCI_CAP_NUTMRS_SHIFT) + 1U;
  DEBUG ((DEBUG_INFO, "Tank3 UFSHCI: base=0x%lx size=0x%x\n", Base, Size));
  DEBUG ((DEBUG_INFO, "Tank3 UFSHCI: CAP=0x%08x VER=0x%08x\n", Cap, Version));
  DEBUG ((DEBUG_INFO, "Tank3 UFSHCI: HCS=0x%08x HCE=0x%08x\n", Hcs, Hce));
  DEBUG ((DEBUG_INFO, "Tank3 UFSHCI: IS=0x%08x IE=0x%08x\n", Is, Ie));
  DEBUG ((DEBUG_INFO, "Tank3 UFSHCI: version=%u.%u UTRL slots=%u UTMR slots=%u\n",
    UFSHCI_VER_MAJOR (Version), UFSHCI_VER_MINOR (Version), Nutrs, Nutmrs));
  DEBUG ((DEBUG_INFO, "Tank3 UFSHCI: 64-bit addressing=%u device-present=%u controller-enabled=%u\n",
    (Cap & UFSHCI_CAP_64AS) ? 1U : 0U,
    (Hcs & UFSHCI_HCS_DP) ? 1U : 0U,
    (Hce & UFSHCI_HCE_ENABLE) ? 1U : 0U));
  if ((Cap == 0xFFFFFFFFU) || (Version == 0xFFFFFFFFU) ||
      (Hcs == 0xFFFFFFFFU) || (Hce == 0xFFFFFFFFU) ||
      (Cap == 0U) || (Version == 0U)) {
    DEBUG ((DEBUG_ERROR, "Tank3 UFSHCI: suspicious register signature; do not enable controller.\n"));
    return EFI_DEVICE_ERROR;
  }
  return EFI_SUCCESS;
}
