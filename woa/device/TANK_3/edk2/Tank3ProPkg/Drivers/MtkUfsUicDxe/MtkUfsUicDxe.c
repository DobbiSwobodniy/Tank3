#include <Uefi.h>
#include <Library/UefiLib.h>
#include <Library/DebugLib.h>
#include <Library/BaseLib.h>
#include <Library/MmioLib.h>
#include <Library/TimerLib.h>
#include <Library/PcdLib.h>
#include "../../Include/MtkUfsRegs.h"
#include "../../Include/MtkUfsUic.h"
#define UFSHCI_IS_UCCS (1U<<10)
#define UFSHCI_HCS_UCRDY (1U<<3)
#define UFSHCI_UIC_TIMEOUT_US 100000U
/*
 * Bounded UIC transport. It is not called by entry point. The platform-specific
 * power/clock/reset, PHY and DMA/IOMMU sequence is still unknown. The safety
 * PCD is FALSE by default and HC base/size PCDs remain zero.
 */
EFI_STATUS MtkUfsIssueUicCommand(IN UINTN HcBase,IN UINT32 HcSize,IN UINT32 Opcode,IN UINT32 Arg1,IN UINT32 Arg2,IN UINT32 Arg3,OUT UINT32 *ResponseArg2 OPTIONAL,OUT UINT32 *ResponseArg3 OPTIONAL)
{
  UINT32 Hcs,InterruptStatus,Elapsed;
  if((HcBase==0)||((HcBase&3U)!=0)||(HcSize<(UFSHCI_REG_UICARG3+sizeof(UINT32)))||((HcBase+HcSize)<HcBase)||(Opcode>0xFFU))return EFI_INVALID_PARAMETER;
  Hcs=MmioRead32(HcBase+UFSHCI_REG_HCS);
  if((Hcs==0xFFFFFFFFU)||((Hcs&UFSHCI_HCS_UCRDY)==0))return EFI_NOT_READY;
  MmioWrite32(HcBase+UFSHCI_REG_IS,UFSHCI_IS_UCCS);MemoryFence();
  MmioWrite32(HcBase+UFSHCI_REG_UICARG1,Arg1);MmioWrite32(HcBase+UFSHCI_REG_UICARG2,Arg2);MmioWrite32(HcBase+UFSHCI_REG_UICARG3,Arg3);MemoryFence();
  MmioWrite32(HcBase+UFSHCI_REG_UICCMD,Opcode);MemoryFence();
  for(Elapsed=0;Elapsed<UFSHCI_UIC_TIMEOUT_US;Elapsed+=10U){
    InterruptStatus=MmioRead32(HcBase+UFSHCI_REG_IS);
    if(InterruptStatus==0xFFFFFFFFU)return EFI_DEVICE_ERROR;
    if((InterruptStatus&UFSHCI_IS_UCCS)!=0){
      if(ResponseArg2!=NULL)*ResponseArg2=MmioRead32(HcBase+UFSHCI_REG_UICARG2);
      if(ResponseArg3!=NULL)*ResponseArg3=MmioRead32(HcBase+UFSHCI_REG_UICARG3);
      MmioWrite32(HcBase+UFSHCI_REG_IS,UFSHCI_IS_UCCS);MemoryFence();return EFI_SUCCESS;
    }
    MicroSecondDelay(10U);
  }
  DEBUG((DEBUG_ERROR,"Tank3 UFS UIC: opcode 0x%x timed out.\n",Opcode));return EFI_TIMEOUT;
}
EFI_STATUS EFIAPI MtkUfsUicEntryPoint(IN EFI_HANDLE ImageHandle,IN EFI_SYSTEM_TABLE *SystemTable)
{
  UINT64 Base;UINT32 Size;
  Base=PcdGet64(PcdMtkUfsHcBase);Size=PcdGet32(PcdMtkUfsHcSize);
  if(!PcdGetBool(PcdMtkUfsAllowUicCommands)){DEBUG((DEBUG_INFO,"Tank3 UFS UIC: transport built; execution disabled by safety PCD.\n"));return EFI_SUCCESS;}
  if((Base==0)||((Base&3U)!=0)||(Size<(UFSHCI_REG_UICARG3+sizeof(UINT32)))||((Base+Size)<Base)){DEBUG((DEBUG_ERROR,"Tank3 UFS UIC: unsafe HC window; commands remain disabled.\n"));return EFI_INVALID_PARAMETER;}
  DEBUG((DEBUG_WARN,"Tank3 UFS UIC: enabled window configured, but no probe command is auto-issued.\n"));return EFI_SUCCESS;
}
