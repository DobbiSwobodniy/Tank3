// SPDX-License-Identifier: BSD-2-Clause-Patent
#include <Uefi.h>
#include <Library/DebugLib.h>
#include <Library/UefiLib.h>
#include <MtkUfsClockTopology.h>
/** Emit the MT6895 UFS clock/reset dependency map without touching hardware. */
EFI_STATUS EFIAPI MtkUfsTopologyAuditEntryPoint(IN EFI_HANDLE ImageHandle, IN EFI_SYSTEM_TABLE *SystemTable)
{
  UINTN Index;
  DEBUG((DEBUG_INFO,"Tank3 UFS topology: MT6895, audit-only mode.\n"));
  for(Index=0;Index<MTK_UFS_CLOCK_TOPOLOGY_COUNT;++Index){
    CONST MTK_UFS_CLOCK_DESC *Clock=&mMtkUfsClockTopology[Index];
    DEBUG((DEBUG_INFO,"Tank3 UFS clock: %a parent=%a gate_bit=%u block=%a\n",Clock->Name,Clock->Parent,(UINT32)Clock->GateBit,Clock->IsPdn?"PDN":"AO"));
  }
  DEBUG((DEBUG_INFO,"Tank3 UFS mux IDs: ufs_fde=%u ufs=%u; mux rates/selectors not programmed.\n",MTK_UFS_TOPCKGEN_UFS_FDE_MUX_ID,MTK_UFS_TOPCKGEN_UFS_MUX_ID));
  DEBUG((DEBUG_INFO,"Tank3 UFS reset map: AO UniPro id=%u, PDN crypto id=%u, PDN HCI id=%u; command offsets +0x%x/+0x%x.\n",
    MTK_UFS_AO_UNIPRO_RESET_ID,MTK_UFS_PDN_CRYPTO_RESET_ID,MTK_UFS_PDN_HCI_RESET_ID,MTK_UFS_AO_RESET_SET_OFFSET,MTK_UFS_AO_RESET_CLR_OFFSET));
  DEBUG((DEBUG_WARN,"Tank3 UFS topology audit only: no power, clock, reset or MMIO operation performed.\n"));
  return EFI_SUCCESS;
}
