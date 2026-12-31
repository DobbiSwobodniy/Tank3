#include <Uefi.h>
#include <Library/UefiLib.h>
#include <Library/DebugLib.h>
#include <Library/MmioLib.h>
#include <Library/PcdLib.h>
#define MT6895_UFSAO_CG_SET 0x04U
#define MT6895_UFSAO_CG_CLR 0x08U
#define MT6895_UFSAO_CG_STATE_SET 0x04U
#define MT6895_UFSAO_CG_STATE_CLR 0x08U
#define MT6895_UFSAO_CG_VALID_MASK 0x0000011FU
#define MT6895_UFSAO_REQUIRED_MASK ((1U<<0)|(1U<<1)|(1U<<2)|(1U<<3)|(1U<<4)|(1U<<8))
EFI_STATUS EFIAPI MtkUfsAoClockEntryPoint(IN EFI_HANDLE ImageHandle, IN EFI_SYSTEM_TABLE *SystemTable)
{
  UINT64 Base; UINT32 GateStateSet,GateStateClr,AfterSet,AfterClr,GateMask;
  Base=PcdGet64(PcdMtkUfsAoCfgBase);
  if(Base==0){DEBUG((DEBUG_WARN,"Tank3 UFS AO: base unset; inert.\n"));return EFI_UNSUPPORTED;}
  if(((Base&3U)!=0)||((Base+0x1000U)<Base)){DEBUG((DEBUG_ERROR,"Tank3 UFS AO: invalid base 0x%lx\n",Base));return EFI_INVALID_PARAMETER;}
  GateStateSet=MmioRead32((UINTN)(Base+MT6895_UFSAO_CG_STATE_SET));
  GateStateClr=MmioRead32((UINTN)(Base+MT6895_UFSAO_CG_STATE_CLR));
  if((GateStateSet&MT6895_UFSAO_CG_VALID_MASK)!=(GateStateClr&MT6895_UFSAO_CG_VALID_MASK)){
    DEBUG((DEBUG_ERROR,"Tank3 UFS AO: SET/CLR readback mismatch %08x/%08x\n",GateStateSet,GateStateClr));return EFI_DEVICE_ERROR;}
  GateMask=GateStateSet&MT6895_UFSAO_CG_VALID_MASK;
  DEBUG((DEBUG_INFO,"Tank3 UFS AO: status(+04)=0x%08x; valid=0x%08x\n",GateStateSet,GateMask));
  DEBUG((DEBUG_INFO,"Tank3 UFS AO gates (bit=1 gated/off, bit=0 running): tx=%u rx0=%u rx1=%u unipro_sys=%u unipro_sap=%u phy_sap=%u\n",
    (GateMask>>0)&1U,(GateMask>>1)&1U,(GateMask>>2)&1U,(GateMask>>3)&1U,(GateMask>>4)&1U,(GateMask>>8)&1U));
  if(!PcdGetBool(PcdMtkUfsEnableAoClocks)){DEBUG((DEBUG_INFO,"Tank3 UFS AO: clock writes disabled; read-only.\n"));return EFI_SUCCESS;}
  MmioWrite32((UINTN)(Base+MT6895_UFSAO_CG_CLR),MT6895_UFSAO_REQUIRED_MASK);
  AfterSet=MmioRead32((UINTN)(Base+MT6895_UFSAO_CG_STATE_SET));
  AfterClr=MmioRead32((UINTN)(Base+MT6895_UFSAO_CG_STATE_CLR));
  DEBUG((DEBUG_INFO,"Tank3 UFS AO: requested=0x%08x state-after SET/CLR=0x%08x/0x%08x\n",MT6895_UFSAO_REQUIRED_MASK,AfterSet,AfterClr));
  if(((AfterSet^AfterClr)&MT6895_UFSAO_CG_VALID_MASK)!=0||(AfterSet&MT6895_UFSAO_REQUIRED_MASK)!=0){DEBUG((DEBUG_ERROR,"Tank3 UFS AO: gate readback mismatch.\n"));return EFI_DEVICE_ERROR;}
  return EFI_SUCCESS;
}
