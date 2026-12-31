#ifndef MTK_UFS_QUERY_H
#define MTK_UFS_QUERY_H
#include <Uefi.h>
#include "MtkUfsDma.h"

/*
 * Builds a standard READ_DESC Query UPIU in Ucd->Command. Query descriptors
 * return in the UCD response UPIU data segment; no PRDT entries are required.
 */
EFI_STATUS
MtkUfsBuildQueryDescriptorRequest (
  OUT UFS_COMMAND_DESCRIPTOR *Ucd,
  IN UINT8 Tag,
  IN UINT8 Idn,
  IN UINT8 Index,
  IN UINT8 Selector,
  IN UINT16 Length
  );

EFI_STATUS
MtkUfsParseQueryDescriptorResponse (
  IN CONST UFS_COMMAND_DESCRIPTOR *Ucd,
  IN UINT8 ExpectedTag,
  IN UINT8 ExpectedIdn,
  IN UINT8 ExpectedIndex,
  IN UINT8 ExpectedSelector,
  OUT UINT8 *Descriptor,
  IN UINTN DescriptorCapacity,
  OUT UINTN *DescriptorLength
  );

#endif
