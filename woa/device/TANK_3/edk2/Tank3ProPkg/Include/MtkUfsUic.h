#ifndef TANK3_MTK_UFS_UIC_H
#define TANK3_MTK_UFS_UIC_H
#include <Uefi.h>
/*
 * Low-level UFSHCI UIC transport primitive.
 * This routine is intentionally not called by MtkUfsUicEntryPoint().
 * The platform integrator must establish power, clocks, reset, PHY,
 * MMIO accessibility and execution-level safety before any caller uses it.
 */
EFI_STATUS
MtkUfsIssueUicCommand (
  IN UINTN   HcBase,
  IN UINT32  HcSize,
  IN UINT32  Opcode,
  IN UINT32  Arg1,
  IN UINT32  Arg2,
  IN UINT32  Arg3,
  OUT UINT32  *ResponseArg2 OPTIONAL,
  OUT UINT32  *ResponseArg3 OPTIONAL
  );
#endif
