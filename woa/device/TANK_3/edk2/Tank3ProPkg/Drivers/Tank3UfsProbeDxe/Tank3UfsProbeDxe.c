/** @file
  Read-only UFSHCI register probe for the Unihertz Tank 3 Pro.

  This driver performs MMIO reads only. It does not enable clocks, toggle
  resets, change HCE, ring UTRL/UTMRL doorbells, allocate DMA buffers, or
  issue UFS commands. Run it only when UFS0 is known to be powered and its
  MMIO aperture is accessible: even a read-only access to a clock-gated or
  powered-off register block can fault or stall the CPU.

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

#include <PiDxe.h>

#include <Library/DebugLib.h>
#include <Library/IoLib.h>
#include <Library/PcdLib.h>

#define TANK3_UFS_MMIO_SIZE       0x2300U

#define UFS_REG_CAP               0x0000U
#define UFS_REG_VER               0x0008U
#define UFS_REG_IS                0x0020U
#define UFS_REG_IE                0x0024U
#define UFS_REG_HCS               0x0030U
#define UFS_REG_HCE               0x0034U
#define UFS_REG_UTRLBA            0x0050U
#define UFS_REG_UTRLBAU           0x0054U
#define UFS_REG_UTRLDBR           0x0058U
#define UFS_REG_UTRLRSR           0x0060U
#define UFS_REG_UTMRLBA           0x0070U
#define UFS_REG_UTMRLBAU          0x0074U
#define UFS_REG_UTMRLDBR          0x0078U
#define UFS_REG_UTMRLRSR          0x0080U
#define UFS_REG_XOUFS_CTRL        0x0140U
#define UFS_REG_REFCLK_CTRL       0x0144U

EFI_STATUS
EFIAPI
Tank3UfsProbeDxeEntryPoint (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  UINTN   Base;
  UINT32  Cap;
  UINT32  Ver;
  UINT32  Is;
  UINT32  Ie;
  UINT32  Hcs;
  UINT32  Hce;
  UINT32  UtrlBa;
  UINT32  UtrlBaU;
  UINT32  UtrlDbr;
  UINT32  UtrlRsr;
  UINT32  UtmrlBa;
  UINT32  UtmrlBaU;
  UINT32  UtmrlDbr;
  UINT32  UtmrlRsr;
  UINT32  XoufsCtrl;
  UINT32  RefclkCtrl;

  (VOID)ImageHandle;
  (VOID)SystemTable;

  Base = FixedPcdGet32 (PcdUfsHostControllerBase);
  if ((Base == 0) || ((Base & 0x3U) != 0)) {
    DEBUG ((DEBUG_ERROR, "Tank3UfsProbe: invalid UFS base 0x%lx\n", (UINT64)Base));
    return EFI_INVALID_PARAMETER;
  }

  //
  // Read only. The platform must ensure UFS0 is powered and the register
  // aperture is accessible before dispatching this diagnostic driver.
  //
  Cap       = MmioRead32 (Base + UFS_REG_CAP);
  Ver       = MmioRead32 (Base + UFS_REG_VER);
  Is        = MmioRead32 (Base + UFS_REG_IS);
  Ie        = MmioRead32 (Base + UFS_REG_IE);
  Hcs       = MmioRead32 (Base + UFS_REG_HCS);
  Hce       = MmioRead32 (Base + UFS_REG_HCE);
  UtrlBa    = MmioRead32 (Base + UFS_REG_UTRLBA);
  UtrlBaU   = MmioRead32 (Base + UFS_REG_UTRLBAU);
  UtrlDbr   = MmioRead32 (Base + UFS_REG_UTRLDBR);
  UtrlRsr   = MmioRead32 (Base + UFS_REG_UTRLRSR);
  UtmrlBa   = MmioRead32 (Base + UFS_REG_UTMRLBA);
  UtmrlBaU  = MmioRead32 (Base + UFS_REG_UTMRLBAU);
  UtmrlDbr  = MmioRead32 (Base + UFS_REG_UTMRLDBR);
  UtmrlRsr  = MmioRead32 (Base + UFS_REG_UTMRLRSR);
  XoufsCtrl = MmioRead32 (Base + UFS_REG_XOUFS_CTRL);
  RefclkCtrl = MmioRead32 (Base + UFS_REG_REFCLK_CTRL);

  DEBUG ((DEBUG_INFO, "Tank3UfsProbe: base=0x%lx size=0x%x\n", (UINT64)Base, TANK3_UFS_MMIO_SIZE));
  DEBUG ((DEBUG_INFO, "Tank3UfsProbe: CAP=0x%08x VER=0x%08x HCS=0x%08x HCE=0x%08x\n", Cap, Ver, Hcs, Hce));
  DEBUG ((DEBUG_INFO, "Tank3UfsProbe: IS=0x%08x IE=0x%08x XOUFS_CTRL=0x%08x REFCLK_CTRL=0x%08x\n", Is, Ie, XoufsCtrl, RefclkCtrl));
  DEBUG ((DEBUG_INFO, "Tank3UfsProbe: UTRLBA=0x%08x:%08x DBR=0x%08x RSR=0x%08x\n", UtrlBaU, UtrlBa, UtrlDbr, UtrlRsr));
  DEBUG ((DEBUG_INFO, "Tank3UfsProbe: UTMRLBA=0x%08x:%08x DBR=0x%08x RSR=0x%08x\n", UtmrlBaU, UtmrlBa, UtmrlDbr, UtmrlRsr));

  if ((Cap == 0xFFFFFFFFU) || (Ver == 0xFFFFFFFFU) ||
      (Hcs == 0xFFFFFFFFU) || (Hce == 0xFFFFFFFFU))
  {
    DEBUG ((DEBUG_ERROR, "Tank3UfsProbe: UFS MMIO reads returned all-ones; controller may be unpowered or inaccessible\n"));
    return EFI_DEVICE_ERROR;
  }

  DEBUG ((DEBUG_INFO, "Tank3UfsProbe: read-only probe complete; no UFS command submitted\n"));
  return EFI_SUCCESS;
}
