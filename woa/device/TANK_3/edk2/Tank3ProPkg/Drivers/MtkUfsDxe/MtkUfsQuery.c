#include <Uefi.h>
#include <Library/BaseMemoryLib.h>
#include "Include/MtkUfsQuery.h"

STATIC UINT16 MtkUfsQueryReadBe16(IN CONST UINT8 *Buffer)
{return (UINT16)(((UINT16)Buffer[0]<<8)|Buffer[1]);}
STATIC UINT16 MtkUfsQueryCpuToBe16(IN UINT16 Value)
{
#if defined(MDE_CPU_LITTLE_ENDIAN)
 return (UINT16)((Value>>8)|(Value<<8));
#else
 return Value;
#endif
}
EFI_STATUS
MtkUfsBuildQueryDescriptorRequest (
  OUT UFS_COMMAND_DESCRIPTOR *Ucd,
  IN UINT8 Tag,
  IN UINT8 Idn,
  IN UINT8 Index,
  IN UINT8 Selector,
  IN UINT16 Length
  )
{
  UFS_QUERY_UPIU *Request;
  if((Ucd==NULL)||(Selector!=0)||(Length<2U)||(Length>255U))
    return EFI_INVALID_PARAMETER;
  if(((Idn==UFS_QUERY_DESC_IDN_DEVICE)||(Idn==UFS_QUERY_DESC_IDN_GEOMETRY))&&(Index!=0))
    return EFI_INVALID_PARAMETER;
  if((Idn==UFS_QUERY_DESC_IDN_UNIT)&&(Index>7U))
    return EFI_INVALID_PARAMETER;
  if((Idn!=UFS_QUERY_DESC_IDN_DEVICE)&&(Idn!=UFS_QUERY_DESC_IDN_UNIT)&&
     (Idn!=UFS_QUERY_DESC_IDN_GEOMETRY))
    return EFI_UNSUPPORTED;

  ZeroMem(Ucd,sizeof(*Ucd));
  Request=(UFS_QUERY_UPIU *)&Ucd->Command;
  Request->Header.TransactionType=UFS_UPIU_TRANSACTION_QUERY_REQ;
  Request->Header.Flags=0;
  Request->Header.Lun=0;
  Request->Header.TaskTag=Tag;
  /* command_set_type is reserved/zero for Query UPIUs. */
  Request->Header.QueryFunction=UFS_UPIU_QUERY_FUNC_STANDARD_READ;
  Request->Header.Response=0;
  Request->Header.Status=0;
  Request->Header.EhsLength=0;
  Request->Header.DeviceInformation=0;
  Request->Header.DataSegmentLength=MtkUfsQueryCpuToBe16(0);
  Request->Opcode=UFS_UPIU_QUERY_OPCODE_READ_DESC;
  Request->Idn=Idn;
  Request->Index=Index;
  Request->Selector=Selector;
  Request->ReservedOsf=0;
  Request->Length=MtkUfsQueryCpuToBe16(Length);
  Request->Value=0;
  Request->Reserved[0]=0;
  Request->Reserved[1]=0;
  return EFI_SUCCESS;
}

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
  )
{
  CONST UINT8 *ResponseBuffer;
  CONST UFS_QUERY_UPIU *Response;
  UINT16 DataLength;
  UINT16 QueryLength;
  UINTN ActualDescriptorLength;
  CONST UINT8 *DescriptorData;

  if((Ucd==NULL)||(Descriptor==NULL)||(DescriptorLength==NULL))
    return EFI_INVALID_PARAMETER;
  *DescriptorLength=0;
  if(DescriptorCapacity<2U)
    return EFI_BAD_BUFFER_SIZE;

  ResponseBuffer=Ucd->Response;
  Response=(CONST UFS_QUERY_UPIU *)ResponseBuffer;
  if(Response->Header.TransactionType!=UFS_UPIU_TRANSACTION_QUERY_RSP)
    return EFI_DEVICE_ERROR;
  if((Response->Header.Lun!=0)||(Response->Header.TaskTag!=ExpectedTag)||
     (Response->Header.CommandSetType!=0)||
     (Response->Header.QueryFunction!=UFS_UPIU_QUERY_FUNC_STANDARD_READ))
    return EFI_DEVICE_ERROR;

  if(Response->Header.Response==UFS_QUERY_RESULT_INVALID_IDN)
    return EFI_UNSUPPORTED;
  if(Response->Header.Response!=UFS_QUERY_RESULT_SUCCESS)
    return EFI_DEVICE_ERROR;

  if((Response->Opcode!=UFS_UPIU_QUERY_OPCODE_READ_DESC)||
     (Response->Idn!=ExpectedIdn)||(Response->Index!=ExpectedIndex)||
     (Response->Selector!=ExpectedSelector))
    return EFI_INVALID_PARAMETER;

  DataLength=MtkUfsQueryReadBe16((CONST UINT8 *)&Response->Header.DataSegmentLength);
  QueryLength=MtkUfsQueryReadBe16((CONST UINT8 *)&Response->Length);
  if((DataLength<2U)||(DataLength>(UFS_UCD_RESPONSE_AREA_BYTES-sizeof(UFS_QUERY_UPIU)))||
     (QueryLength<DataLength)||(QueryLength>DescriptorCapacity))
    return EFI_BAD_BUFFER_SIZE;

  DescriptorData=ResponseBuffer+sizeof(UFS_QUERY_UPIU);
  ActualDescriptorLength=DescriptorData[0];
  if((ActualDescriptorLength<2U)||(ActualDescriptorLength>DataLength)||
     (ActualDescriptorLength>DescriptorCapacity))
    return EFI_BAD_BUFFER_SIZE;
  if(DescriptorData[1]!=ExpectedIdn)
    return EFI_INVALID_PARAMETER;
  if((ExpectedIdn==UFS_QUERY_DESC_IDN_UNIT)&&(DescriptorData[2]!=ExpectedIndex))
    return EFI_INVALID_PARAMETER;

  CopyMem(Descriptor,DescriptorData,ActualDescriptorLength);
  *DescriptorLength=ActualDescriptorLength;
  return EFI_SUCCESS;
}
