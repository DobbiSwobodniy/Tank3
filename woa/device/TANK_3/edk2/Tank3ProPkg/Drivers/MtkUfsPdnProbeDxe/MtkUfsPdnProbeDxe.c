// SPDX-License-Identifier: BSD-2-Clause-Patent
#include <Uefi.h>
#include <Library/DebugLib.h>
#include <Library/MmioLib.h>
#include <Library/PcdLib.h>
#define MT6895_UFSPDN_CG_STATE_SET 0x04U
#define MT6895_UFSPDN_CG_STATE_CLR 0x08U
#define MT6895_UFSPDN_CG_VALID_MASK 0x00000003U
#define MT6895_UFSPDN_CG_UFSHCI BIT0
#define MT6895_UFSPDN_CG_AES BIT1
/**
  Read-only Stage-2 PDN clock-state probe.
  PDN is inside UFS0; no MMIO occurs unless PcdMtkUfs0PowerDomainOn is TRUE.
  This module never writes clock gates/resets, touches UFSHCI, or powers domain on.
**/
EFI_STATUS EFIAPI MtkUfsPdnProbeEntryPoint(IN EFI_HANDLE ImageHandle, IN EFI_SYSTEM_TABLE *SystemTable)
{
  UINT64 Base; UINT32 StateSet,StateClr;
  if(!PcdGetBool(PcdMtkUfs0PowerDomainOn)){DEBUG((DEBUG_WARN,"Tank3 UFS PDN: skipped; UFS0 power-domain ON state not proven.\n"));return EFI_UNSUPPORTED;}
  Base=PcdGet64(PcdMtkUfsPdnCfgBase);
  if((Base==0)||((Base&3U)!=0)||((Base+0x1000U)<Base)){DEBUG((DEBUG_ERROR,"Tank3 UFS PDN: invalid base 0x%lx\n",Base));return EFI_INVALID_PARAMETER;}
  StateSet=MmioRead32((UINTN)(Base+MT6895_UFSPDN_CG_STATE_SET));
  StateClr=MmioRead32((UINTN)(Base+MT6895_UFSPDN_CG_STATE_CLR));
  DEBUG((DEBUG_INFO,"Tank3 UFS PDN: gate status SET/CLR=0x%08x/0x%08x valid=0x%08x\n",StateSet,StateClr,StateSet&MT6895_UFSPDN_CG_VALID_MASK));
  if((StateSet&MT6895_UFSPDN_CG_VALID_MASK)!=(StateClr&MT6895_UFSPDN_CG_VALID_MASK)){DEBUG((DEBUG_ERROR,"Tank3 UFS PDN: SET/CLR readback mismatch.\n"));return EFI_DEVICE_ERROR;}
  DEBUG((DEBUG_INFO,"Tank3 UFS PDN gates (1=gated/off, 0=running): ufshci=%u aes=%u\n",
    (StateSet&MT6895_UFSPDN_CG_UFSHCI)?1U:0U,(StateSet&MT6895_UFSPDN_CG_AES)?1U:0U));
  if(StateSet==0xFFFFFFFFU){DEBUG((DEBUG_ERROR,"Tank3 UFS PDN: all-ones signature; reject PDN state.\n"));return EFI_DEVICE_ERROR;}
  return EFI_SUCCESS;
}
