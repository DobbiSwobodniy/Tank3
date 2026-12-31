#include <Uefi.h>
#include <Library/ArmSmcLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/PcdLib.h>
#include <MtkUfsSip.h>
EFI_STATUS MtkUfsSipBuildArgs(OUT ARM_SMC_ARGS *Args,IN UINTN Command,IN UINTN V1,IN UINTN V2,IN UINTN HostId,IN UINTN V3,IN UINTN V4,IN UINTN V5)
{
  if((Args==NULL)||(HostId>MAX_UINT32)||(Command==0)||((Command&(Command-1U))!=0)||((Command&MTK_UFS_SIP_SUPPORTED_MASK)==0))return EFI_INVALID_PARAMETER;
  ZeroMem(Args,sizeof(*Args));
  Args->Arg0=MTK_SIP_UFS_CONTROL; Args->Arg1=Command; Args->Arg2=V1; Args->Arg3=V2; Args->Arg4=HostId; Args->Arg5=V3; Args->Arg6=V4; Args->Arg7=V5;
  return EFI_SUCCESS;
}
EFI_STATUS MtkUfsSipCall(IN UINTN Command,IN UINTN V1,IN UINTN V2,IN UINTN HostId,IN UINTN V3,IN UINTN V4,IN UINTN V5,OUT UINTN *ReturnCode OPTIONAL)
{
  EFI_STATUS Status; ARM_SMC_ARGS Args;
  if(ReturnCode!=NULL)*ReturnCode=0;
  if(!PcdGetBool(PcdMtkUfsAllowSipCalls))return EFI_UNSUPPORTED;
  Status=MtkUfsSipBuildArgs(&Args,Command,V1,V2,HostId,V3,V4,V5);
  if(EFI_ERROR(Status))return Status;
  ArmCallSmc(&Args);
  if(ReturnCode!=NULL)*ReturnCode=Args.Arg0;
  return (Args.Arg0==0)?EFI_SUCCESS:EFI_DEVICE_ERROR;
}
EFI_STATUS MtkUfsSipMtcmosControl(IN UINTN HostId,IN BOOLEAN On)
{return MtkUfsSipCall(UFS_MTK_SIP_MTCMOS_CTRL,On?1U:0U,0,HostId,0,0,0,NULL);}
EFI_STATUS MtkUfsSipRefClockNotify(IN UINTN HostId,IN BOOLEAN On,IN UINTN Stage)
{
  if((Stage!=MTK_UFS_REFCLK_PRE_CHANGE)&&(Stage!=MTK_UFS_REFCLK_POST_CHANGE))return EFI_INVALID_PARAMETER;
  return MtkUfsSipCall(UFS_MTK_SIP_REF_CLK_NOTIFICATION,On?1U:0U,Stage,HostId,0,0,0,NULL);
}
EFI_STATUS MtkUfsSipDeviceReset(IN UINTN HostId,IN BOOLEAN High)
{return MtkUfsSipCall(UFS_MTK_SIP_DEVICE_RESET,High?1U:0U,0,HostId,0,0,0,NULL);}
EFI_STATUS MtkUfsSipCryptoControl(IN UINTN HostId,IN BOOLEAN Enable)
{return MtkUfsSipCall(UFS_MTK_SIP_CRYPTO_CTRL,Enable?1U:0U,0,HostId,0,0,0,NULL);}
EFI_STATUS MtkUfsSipMphyControl(IN UINTN HostId,IN UINTN Operation)
{
  if((Operation!=MTK_UFS_MPHY_BACKUP)&&(Operation!=MTK_UFS_MPHY_RESTORE))return EFI_INVALID_PARAMETER;
  return MtkUfsSipCall(UFS_MTK_SIP_MPHY_CTRL,Operation,0,HostId,0,0,0,NULL);
}
