#include "MtkUfsDxe.h"
#include <Library/TimerLib.h>
STATIC
EFI_STATUS
UfsCheckRange (
  IN MTK_UFS_PRIVATE *P,
  IN UINTN Offset
  )
{
  if ((P == NULL) || (P->MmioBase == 0) ||
      (P->MmioSize < sizeof (UINT32)) ||
      ((Offset & 3U) != 0) ||
      (Offset > P->MmioSize - sizeof (UINT32)) ||
      (P->MmioBase + Offset < P->MmioBase)) {
    return EFI_INVALID_PARAMETER;
  }
  return EFI_SUCCESS;
}
EFI_STATUS
UfsMmioRead32 (IN MTK_UFS_PRIVATE *P, IN UINTN Offset, OUT UINT32 *Value)
{
  EFI_STATUS Status;
  if (Value == NULL) return EFI_INVALID_PARAMETER;
  Status = UfsCheckRange (P, Offset);
  if (EFI_ERROR (Status)) return Status;
  MemoryFence ();
  *Value = MmioRead32 ((UINTN)P->MmioBase + Offset);
  MemoryFence ();
  return (*Value == 0xFFFFFFFFU) ? EFI_DEVICE_ERROR : EFI_SUCCESS;
}
EFI_STATUS
UfsMmioWrite32 (IN MTK_UFS_PRIVATE *P, IN UINTN Offset, IN UINT32 Value)
{
  EFI_STATUS Status = UfsCheckRange (P, Offset);
  if (EFI_ERROR (Status)) return Status;
  MemoryFence ();
  MmioWrite32 ((UINTN)P->MmioBase + Offset, Value);
  MemoryFence ();
  return EFI_SUCCESS;
}
STATIC
EFI_STATUS
UfsWaitHcsBit (IN MTK_UFS_PRIVATE *P, IN UINT32 Mask, IN BOOLEAN Set)
{
  EFI_STATUS Status;
  UINT32 Hcs;
  UINTN Count;
  for (Count = 0; Count < UFS_POLL_LIMIT; ++Count) {
    Status = UfsMmioRead32 (P, UFS_REG_HCS, &Hcs);
    if (EFI_ERROR (Status)) return Status;
    if (((Hcs & Mask) != 0) == Set) return EFI_SUCCESS;
    MicroSecondDelay (10);
  }
  return EFI_TIMEOUT;
}
EFI_STATUS
UfsUicExec (IN MTK_UFS_PRIVATE *P, IN UINT32 Opcode, IN UINT32 Arg1, IN UINT32 Arg2, IN UINT32 Arg3)
{
  EFI_STATUS Status;
  UINT32 Hcs, Is, Result;
  UINTN Count;
  if ((P == NULL) || P->UicBusy || (Opcode > 0xFFU)) return EFI_NOT_READY;
  P->UicBusy = TRUE;
  Status = UfsMmioRead32 (P, UFS_REG_HCS, &Hcs);
  if (EFI_ERROR (Status) || ((Hcs & UFS_HCS_UCRDY) == 0)) {
    Status = EFI_NOT_READY;
    goto Done;
  }
  Status = UfsMmioWrite32 (P, UFS_REG_IS, UFS_INT_UCCS);
  if (EFI_ERROR (Status)) goto Done;
  Status = UfsMmioWrite32 (P, UFS_REG_UICARG1, Arg1);
  if (EFI_ERROR (Status)) goto Done;
  Status = UfsMmioWrite32 (P, UFS_REG_UICARG2, Arg2);
  if (EFI_ERROR (Status)) goto Done;
  Status = UfsMmioWrite32 (P, UFS_REG_UICARG3, Arg3);
  if (EFI_ERROR (Status)) goto Done;
  MemoryFence ();
  Status = UfsMmioWrite32 (P, UFS_REG_UICCMD, Opcode);
  if (EFI_ERROR (Status)) goto Done;
  for (Count = 0; Count < UFS_POLL_LIMIT; ++Count) {
    Status = UfsMmioRead32 (P, UFS_REG_IS, &Is);
    if (EFI_ERROR (Status)) goto Done;
    if ((Is & UFS_INT_UCCS) != 0) {
      Status = UfsMmioRead32 (P, UFS_REG_UICARG2, &Result);
      if (EFI_ERROR (Status)) goto Done;
      Status = UfsMmioWrite32 (P, UFS_REG_IS, UFS_INT_UCCS);
      if (EFI_ERROR (Status)) goto Done;
      Status = ((Result & 0xFFU) == 0) ? EFI_SUCCESS : EFI_DEVICE_ERROR;
      goto Done;
    }
    MicroSecondDelay (10);
  }
  Status = EFI_TIMEOUT;
Done:
  P->UicBusy = FALSE;
  return Status;
}
EFI_STATUS
UfsConfigureUtrl (IN MTK_UFS_PRIVATE *P)
{
  EFI_STATUS Status;
  UINT32 RunStop, Cap;
  UINTN Count;
  if ((P == NULL) || (P->Utrl.Host == NULL) ||
      !P->Utrl.Mapped || !P->Utrl.DeviceAddressValid ||
      (P->Utrl.DeviceAddress == 0) ||
      ((P->Utrl.DeviceAddress & (UFS_UTRL_ALIGN - 1U)) != 0) ||
      (P->Utrl.Size < 32U)) {
    return EFI_INVALID_PARAMETER;
  }
  Status = UfsMmioRead32 (P, UFS_REG_CAP, &Cap);
  if (EFI_ERROR (Status)) return Status;
  if (((Cap & UFS_CAP_64AS) == 0) && (P->Utrl.DeviceAddress > MAX_UINT32)) {
    return EFI_UNSUPPORTED;
  }
  Status = UfsMmioRead32 (P, UFS_REG_UTRLRSR, &RunStop);
  if (EFI_ERROR (Status)) return Status;
  if ((RunStop & UFS_UTRLRSR_RUN) != 0) {
    Status = UfsMmioWrite32 (P, UFS_REG_UTRLRSR, 0);
    if (EFI_ERROR (Status)) return Status;
    Status = UfsWaitHcsBit (P, UFS_HCS_UTRLRDY, FALSE);
    if (EFI_ERROR (Status)) return Status;
  }
  Status = UfsMmioWrite32 (P, UFS_REG_UTRLBA, (UINT32)P->Utrl.DeviceAddress);
  if (EFI_ERROR (Status)) return Status;
  Status = UfsMmioWrite32 (P, UFS_REG_UTRLBAU, (UINT32)(P->Utrl.DeviceAddress >> 32));
  if (EFI_ERROR (Status)) return Status;
  MemoryFence ();
  Status = UfsMmioWrite32 (P, UFS_REG_UTRLRSR, UFS_UTRLRSR_RUN);
  if (EFI_ERROR (Status)) return Status;
  Status = UfsWaitHcsBit (P, UFS_HCS_UTRLRDY, TRUE);
  if (EFI_ERROR (Status)) {
    UfsMmioWrite32 (P, UFS_REG_UTRLRSR, 0);
    return Status;
  }
  P->QueueRunning = TRUE;
  return EFI_SUCCESS;
}
EFI_STATUS
UfsExecScsi (IN MTK_UFS_PRIVATE *P, IN UINT8 Lun, IN CONST UINT8 *Cdb,
             IN UINT8 CdbLength, IN VOID *Buffer, IN UINTN BufferSize,
             IN BOOLEAN Read, OUT UINT8 *ScsiStatus)
{
  if ((P == NULL) || (Cdb == NULL) || (ScsiStatus == NULL) ||
      (CdbLength == 0) || (CdbLength > 16) ||
      ((BufferSize != 0) && (Buffer == NULL))) {
    return EFI_INVALID_PARAMETER;
  }
  if (!P->QueueRunning) return EFI_NOT_READY;
  /*
   * Deliberately not issuing a doorbell yet. A valid implementation requires
   * platform DMA mapping/cache maintenance and device-visible addresses;
   * host pointers or AllocateAlignedPages() are not proof of DMA reachability.
   */
  return EFI_UNSUPPORTED;
}
