#include <Uefi.h>
#include <Library/UefiLib.h>
#include <Library/DebugLib.h>
#include <MtkUfsSip.h>
EFI_STATUS EFIAPI MtkUfsDxeEntryPoint(IN EFI_HANDLE ImageHandle, IN EFI_SYSTEM_TABLE *SystemTable)
{
  ARM_SMC_ARGS Args;
  EFI_STATUS Status;
  (VOID)ImageHandle; (VOID)SystemTable;
  /* Build/check the ABI only. No SMC is issued from this entry point. */
  Status=MtkUfsSipBuildArgs(&Args,UFS_MTK_SIP_MTCMOS_CTRL,0,0,0,0,0,0);
  if(EFI_ERROR(Status)||(Args.Arg0!=MTK_SIP_UFS_CONTROL)||(Args.Arg1!=UFS_MTK_SIP_MTCMOS_CTRL)){
    DEBUG((DEBUG_ERROR,"MtkUfsDxe: MTK SiP ABI self-check failed.\n"));return EFI_DEVICE_ERROR;
  }
  DEBUG((DEBUG_WARN,"MtkUfsDxe: platform bring-up not configured; SMC calls disabled; no device claimed.\n"));
  return EFI_UNSUPPORTED;
}
