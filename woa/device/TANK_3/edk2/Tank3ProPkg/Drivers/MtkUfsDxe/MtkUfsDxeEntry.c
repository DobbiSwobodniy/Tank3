#include <Uefi.h>
#include <Library/UefiLib.h>
#include <Library/DebugLib.h>
EFI_STATUS
EFIAPI
MtkUfsDxeEntryPoint(IN EFI_HANDLE ImageHandle, IN EFI_SYSTEM_TABLE *SystemTable)
{
  /*
   * Deliberately no controller binding yet: PCI/ACPI/DT platform discovery and
   * MT6895 power/clock sequencing must be implemented from verified platform
   * data before touching the controller.
   */
  DEBUG((DEBUG_WARN, "MtkUfsDxe: platform bring-up not configured; no device claimed\n"));
  return EFI_UNSUPPORTED;
}
