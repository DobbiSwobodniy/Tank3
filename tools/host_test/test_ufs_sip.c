#include <assert.h>
#include <stdio.h>
#include <Uefi.h>
#include <Library/ArmSmcLib.h>
#include <MtkUfsSip.h>
unsigned char gAllowSipCalls;
static UINTN mSmcCalls;
static ARM_SMC_ARGS mLastArgs;
VOID ArmCallSmc(IN OUT ARM_SMC_ARGS *Args){++mSmcCalls;mLastArgs=*Args;Args->Arg0=0;}
int main(void){
 ARM_SMC_ARGS Args;
 assert(MtkUfsSipBuildArgs(&Args,UFS_MTK_SIP_MTCMOS_CTRL,0,0,0,0,0,0)==EFI_SUCCESS);
 assert(Args.Arg0==0xC2000276U && Args.Arg1==(1U<<9));
 assert(Args.Arg2==0 && Args.Arg3==0 && Args.Arg4==0 && Args.Arg5==0 && Args.Arg6==0 && Args.Arg7==0);
 assert(MtkUfsSipBuildArgs(&Args,UFS_MTK_SIP_MTCMOS_CTRL|UFS_MTK_SIP_DEVICE_RESET,0,0,0,0,0,0)==EFI_INVALID_PARAMETER);
 assert(MtkUfsSipBuildArgs(&Args,0x80000000U,0,0,0,0,0,0)==EFI_INVALID_PARAMETER);
 assert(MtkUfsSipBuildArgs(&Args,UFS_MTK_SIP_MTCMOS_CTRL,0,0,(UINTN)MAX_UINT32+1U,0,0,0)==EFI_INVALID_PARAMETER);
 assert(MtkUfsSipMtcmosControl(0,FALSE)==EFI_UNSUPPORTED && mSmcCalls==0);
 gAllowSipCalls=1;
 assert(MtkUfsSipMtcmosControl(0,FALSE)==EFI_SUCCESS && mSmcCalls==1);
 assert(mLastArgs.Arg0==0xC2000276U && mLastArgs.Arg1==UFS_MTK_SIP_MTCMOS_CTRL && mLastArgs.Arg2==0 && mLastArgs.Arg3==0 && mLastArgs.Arg4==0);
 assert(MtkUfsSipRefClockNotify(0,TRUE,MTK_UFS_REFCLK_PRE_CHANGE)==EFI_SUCCESS);
 assert(mLastArgs.Arg1==UFS_MTK_SIP_REF_CLK_NOTIFICATION && mLastArgs.Arg2==1 && mLastArgs.Arg3==0 && mLastArgs.Arg4==0);
 assert(MtkUfsSipDeviceReset(0,TRUE)==EFI_SUCCESS && mLastArgs.Arg1==UFS_MTK_SIP_DEVICE_RESET && mLastArgs.Arg2==1);
 assert(MtkUfsSipCryptoControl(0,TRUE)==EFI_SUCCESS && mLastArgs.Arg1==UFS_MTK_SIP_CRYPTO_CTRL && mLastArgs.Arg2==1);
 assert(MtkUfsSipMphyControl(0,MTK_UFS_MPHY_RESTORE)==EFI_SUCCESS && mLastArgs.Arg1==UFS_MTK_SIP_MPHY_CTRL && mLastArgs.Arg2==1);
 assert(MtkUfsSipMphyControl(0,2)==EFI_INVALID_PARAMETER);
 puts("PASS: MTK UFS SiP ABI packing, PCD gate and helper argument tests"); return 0;
}
