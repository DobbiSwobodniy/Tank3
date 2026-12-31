#include <Uefi.h>
#include <Library/BaseMemoryLib.h>
#include <MtkUfsDesc.h>
STATIC UINT16 MtkUfsReadBe16(IN CONST UINT8 *Buffer){return (UINT16)(((UINT16)Buffer[0]<<8)|Buffer[1]);}
STATIC UINT64 MtkUfsReadBe64(IN CONST UINT8 *Buffer){return ((UINT64)Buffer[0]<<56)|((UINT64)Buffer[1]<<48)|((UINT64)Buffer[2]<<40)|((UINT64)Buffer[3]<<32)|((UINT64)Buffer[4]<<24)|((UINT64)Buffer[5]<<16)|((UINT64)Buffer[6]<<8)|(UINT64)Buffer[7];}
STATIC EFI_STATUS MtkUfsValidateDescriptor(IN CONST UINT8 *Descriptor,IN UINTN BufferLength,IN UINT8 ExpectedIdn,IN UINTN MinimumLength)
{
 UINTN DescriptorLength;
 if(Descriptor==NULL)return EFI_INVALID_PARAMETER;
 if(BufferLength<MinimumLength)return EFI_BAD_BUFFER_SIZE;
 DescriptorLength=Descriptor[UFS_DESC_HEADER_LENGTH_OFFSET];
 if((DescriptorLength<MinimumLength)||(DescriptorLength>BufferLength))return EFI_BAD_BUFFER_SIZE;
 if(Descriptor[UFS_DESC_HEADER_IDN_OFFSET]!=ExpectedIdn)return EFI_INVALID_PARAMETER;
 return EFI_SUCCESS;
}
EFI_STATUS MtkUfsParseDeviceDescriptor(IN CONST UINT8 *Descriptor,IN UINTN BufferLength,OUT MTK_UFS_DEVICE_INFO *Info)
{
 EFI_STATUS Status;
 if(Info==NULL)return EFI_INVALID_PARAMETER;
 Status=MtkUfsValidateDescriptor(Descriptor,BufferLength,UFS_QUERY_DESC_IDN_DEVICE,UFS_DEVICE_DESC_MIN_LENGTH);
 if(EFI_ERROR(Status))return Status;
 Info->DeviceType=Descriptor[2];Info->NumberOfLus=Descriptor[UFS_DEVICE_DESC_NUM_LU];
 Info->NumberOfWellKnownLus=Descriptor[UFS_DEVICE_DESC_NUM_WLU];
 Info->SpecVersion=MtkUfsReadBe16(Descriptor+UFS_DEVICE_DESC_SPEC_VERSION);
 return EFI_SUCCESS;
}
EFI_STATUS MtkUfsParseUnitDescriptor(IN CONST UINT8 *Descriptor,IN UINTN BufferLength,IN UINT8 ExpectedUnitIndex,OUT MTK_UFS_UNIT_INFO *Info)
{
 EFI_STATUS Status;UINT8 BlockSizeExponent;UINT64 BlockCount;UINT32 BlockSizeBytes;
 if((Info==NULL)||(ExpectedUnitIndex>7U))return EFI_INVALID_PARAMETER;
 Status=MtkUfsValidateDescriptor(Descriptor,BufferLength,UFS_QUERY_DESC_IDN_UNIT,UFS_UNIT_DESC_MIN_LENGTH);
 if(EFI_ERROR(Status))return Status;
 if(Descriptor[UFS_UNIT_DESC_UNIT_INDEX]!=ExpectedUnitIndex)return EFI_INVALID_PARAMETER;
 BlockSizeExponent=Descriptor[UFS_UNIT_DESC_BLOCK_SIZE_EXP];
 if((BlockSizeExponent<9U)||(BlockSizeExponent>16U))return EFI_UNSUPPORTED;
 BlockCount=MtkUfsReadBe64(Descriptor+UFS_UNIT_DESC_BLOCK_COUNT);
 if(BlockCount==0)return EFI_DEVICE_ERROR;
 BlockSizeBytes=(UINT32)(1U<<BlockSizeExponent);
 if(BlockCount>(MAX_UINT64/BlockSizeBytes))return EFI_DEVICE_ERROR;
 ZeroMem(Info,sizeof(*Info));
 Info->UnitIndex=ExpectedUnitIndex;
 Info->Enabled=((Descriptor[UFS_UNIT_DESC_LU_ENABLE]&BIT0)!=0);
 Info->BootLunId=Descriptor[UFS_UNIT_DESC_BOOT_LUN_ID];
 Info->WriteProtect=Descriptor[UFS_UNIT_DESC_WRITE_PROTECT];
 Info->QueueDepth=Descriptor[UFS_UNIT_DESC_QUEUE_DEPTH];
 Info->MemoryType=Descriptor[UFS_UNIT_DESC_MEMORY_TYPE];
 Info->DataReliability=Descriptor[UFS_UNIT_DESC_DATA_RELIABILITY];
 Info->BlockSizeExponent=BlockSizeExponent;
 Info->BlockSizeBytes=BlockSizeBytes;
 Info->LogicalBlockCount=BlockCount;
 Info->CapacityBytes=BlockCount*BlockSizeBytes;
 if(Descriptor[0]>UFS_UNIT_DESC_PROVISIONING)Info->ProvisioningType=Descriptor[UFS_UNIT_DESC_PROVISIONING];
 return EFI_SUCCESS;
}
EFI_STATUS MtkUfsParseGeometryDescriptor(IN CONST UINT8 *Descriptor,IN UINTN BufferLength,OUT MTK_UFS_GEOMETRY_INFO *Info)
{
 EFI_STATUS Status;
 if(Info==NULL)return EFI_INVALID_PARAMETER;
 Status=MtkUfsValidateDescriptor(Descriptor,BufferLength,UFS_QUERY_DESC_IDN_GEOMETRY,UFS_GEOMETRY_DESC_MIN_LENGTH);
 if(EFI_ERROR(Status))return Status;
 Info->DeviceCapacity=MtkUfsReadBe64(Descriptor+UFS_GEOMETRY_DESC_DEVICE_CAP);
 Info->MaximumNumberOfLus=Descriptor[UFS_GEOMETRY_DESC_MAX_NUM_LU];
 return EFI_SUCCESS;
}
