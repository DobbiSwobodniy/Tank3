#ifndef HOST_ARM_SMC_LIB_H
#define HOST_ARM_SMC_LIB_H
#include <Uefi.h>
typedef struct { UINTN Arg0,Arg1,Arg2,Arg3,Arg4,Arg5,Arg6,Arg7,Arg8,Arg9,Arg10,Arg11,Arg12,Arg13,Arg14,Arg15,Arg16,Arg17; } ARM_SMC_ARGS;
VOID ArmCallSmc(IN OUT ARM_SMC_ARGS *Args);
#endif
