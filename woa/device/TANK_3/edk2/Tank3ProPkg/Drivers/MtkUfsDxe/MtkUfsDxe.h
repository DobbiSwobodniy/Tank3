#ifndef MTK_UFS_DXE_H
#define MTK_UFS_DXE_H
#include <Uefi.h>
#include <Library/IoLib.h>
#include <Library/BaseLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/DebugLib.h>
#include "Include/MtkUfsRegs.h"
#include "Include/MtkUfsUpiu.h"
#include "Include/MtkUfsDma.h"
#define UFS_UTRL_SLOTS  1U
#define UFS_UCD_BYTES  1280U
typedef struct {
  EFI_PHYSICAL_ADDRESS MmioBase;
  UINTN                MmioSize;
  UFS_DMA_BUFFER       Utrl;
  UFS_DMA_BUFFER       Ucd;
  UFS_DMA_BUFFER       Data;
  BOOLEAN              UicBusy;
  BOOLEAN              QueueRunning;
  UINT8                TaskTag;
} MTK_UFS_PRIVATE;
EFI_STATUS UfsMmioRead32(MTK_UFS_PRIVATE *P, UINTN Offset, UINT32 *Value);
EFI_STATUS UfsMmioWrite32(MTK_UFS_PRIVATE *P, UINTN Offset, UINT32 Value);
EFI_STATUS UfsUicExec(MTK_UFS_PRIVATE *P, UINT32 Opcode, UINT32 Arg1, UINT32 Arg2, UINT32 Arg3);
EFI_STATUS UfsConfigureUtrl(MTK_UFS_PRIVATE *P);
EFI_STATUS UfsExecScsi(MTK_UFS_PRIVATE *P, UINT8 Lun, CONST UINT8 *Cdb,
                       UINT8 CdbLength, VOID *Buffer, UINTN BufferSize,
                       BOOLEAN Read, UINT8 *ScsiStatus);
#endif
