#ifndef MTK_UFS_DMA_H
#define MTK_UFS_DMA_H
#include <Uefi.h>
#include "MtkUfsUpiu.h"
#define UFS_UCD_COMMAND_OFFSET       0U
#define UFS_UCD_COMMAND_AREA_BYTES   512U
#define UFS_UCD_RESPONSE_OFFSET      512U
#define UFS_UCD_RESPONSE_AREA_BYTES  512U
#define UFS_UCD_PRDT_OFFSET          1024U
#define UFS_PRDT_MAX_BYTES           0x40000U /* 256 KiB, byte-count field is N-1 */
#define UFS_PRDT_MAX_ENTRIES         16U
/* DTB /soc dma-ranges: identity window [0, 64 GiB). This is an aperture guard, not an IOMMU proof. */
#define UFS_DMA_APERTURE_SIZE        0x1000000000ULL
#define UFS_UTRD_DW6_RESPONSE_LENGTH 128U /* 512-byte response area / 4 */
#define UFS_DMA_PAGE_SIZE            4096U
typedef EFI_STATUS (EFIAPI *UFS_DMA_PLATFORM_MAP)(
  IN VOID *Context, IN VOID *HostAddress, IN UINTN Length,
  IN BOOLEAN DeviceWrites, OUT EFI_PHYSICAL_ADDRESS *DeviceAddress,
  OUT VOID **MappingToken);
typedef EFI_STATUS (EFIAPI *UFS_DMA_PLATFORM_UNMAP)(
  IN VOID *Context, IN VOID *MappingToken);
typedef struct {
  VOID                    *Context;
  UFS_DMA_PLATFORM_MAP    Map;
  UFS_DMA_PLATFORM_UNMAP  Unmap;
} UFS_DMA_MAPPING_OPS;
typedef struct {
  EFI_PHYSICAL_ADDRESS Base;
  EFI_PHYSICAL_ADDRESS DeviceAddress;
  UINTN                Size;
  UINTN                AllocationSize;
  UINTN                Pages;
  VOID                 *Host;
  BOOLEAN              DeviceAddressValid;
  BOOLEAN              Mapped;
  VOID                 *MappingToken;
  VOID                 *MappingContext;
  UFS_DMA_PLATFORM_UNMAP Unmap;
} UFS_DMA_BUFFER;
typedef struct {
  UFS_COMMAND_UPIU Command;
  UINT8            CommandPadding[UFS_UCD_COMMAND_AREA_BYTES - sizeof (UFS_COMMAND_UPIU)];
  UINT8            Response[UFS_UCD_RESPONSE_AREA_BYTES];
  UFS_PRDT_ENTRY   Prdt[UFS_PRDT_MAX_ENTRIES];
} UFS_COMMAND_DESCRIPTOR;
EFI_STATUS UfsBuildCommandDescriptor(IN OUT UFS_COMMAND_DESCRIPTOR *Ucd,
  IN UINT64 DataAddress, IN UINTN DataLength, IN UINT8 Lun, IN UINT8 Tag,
  IN CONST UINT8 *Cdb, IN UINT8 CdbLength, IN BOOLEAN Read);
EFI_STATUS UfsBuildUtrd(IN OUT UFS_UTRD *Utrd, IN UINT64 UcdAddress,
  IN UINT16 PrdtEntries);
UINT32 UfsCpuToBe32(IN UINT32 Value);
EFI_STATUS UfsDmaAllocateBuffer(IN UINTN Size, IN UINTN Alignment, OUT UFS_DMA_BUFFER *Buffer);
EFI_STATUS UfsDmaFreeBuffer(IN OUT UFS_DMA_BUFFER *Buffer);
EFI_STATUS UfsDmaMapBuffer(IN OUT UFS_DMA_BUFFER *Buffer,
  IN CONST UFS_DMA_MAPPING_OPS *Ops, IN BOOLEAN DeviceWrites);
EFI_STATUS UfsDmaUnmapBuffer(IN OUT UFS_DMA_BUFFER *Buffer);
EFI_STATUS UfsDmaSyncForDevice(IN VOID *HostAddress, IN UINTN Length, IN BOOLEAN DeviceWrites);
EFI_STATUS UfsDmaSyncForCpu(IN VOID *HostAddress, IN UINTN Length, IN BOOLEAN DeviceWrote);
STATIC_ASSERT(OFFSET_OF(UFS_COMMAND_DESCRIPTOR, Response) == UFS_UCD_RESPONSE_OFFSET, "UCD response offset");
STATIC_ASSERT(OFFSET_OF(UFS_COMMAND_DESCRIPTOR, Prdt) == UFS_UCD_PRDT_OFFSET, "UCD PRDT offset");
STATIC_ASSERT(sizeof (UFS_COMMAND_DESCRIPTOR) == (UFS_UCD_PRDT_OFFSET + (UFS_PRDT_MAX_ENTRIES * sizeof (UFS_PRDT_ENTRY))), "UCD total size");
#endif
