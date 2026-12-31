#include <assert.h>
#include <stdio.h>
#include <Uefi.h>
#include "MtkUfsQuery.h"
static UINT16 Be16(UINT16 v){return (UINT16)((v>>8)|(v<<8));}
int main(void){
 UFS_COMMAND_DESCRIPTOR Ucd;UINT8 Out[255];UINTN OutLen;UFS_QUERY_UPIU *Rsp;
 assert(MtkUfsBuildQueryDescriptorRequest(&Ucd,7,UFS_QUERY_DESC_IDN_UNIT,2,0,255)==EFI_SUCCESS);
 Rsp=(UFS_QUERY_UPIU *)&Ucd.Command;
 assert(Rsp->Header.TransactionType==UFS_UPIU_TRANSACTION_QUERY_REQ);
 assert(Rsp->Header.Lun==0&&Rsp->Header.TaskTag==7&&Rsp->Header.QueryFunction==1);
 assert(Rsp->Header.CommandSetType==0&&Rsp->Header.DataSegmentLength==0);
 assert(Rsp->Opcode==1&&Rsp->Idn==2&&Rsp->Index==2&&Rsp->Selector==0);
 assert(Rsp->Length==Be16(255));
 assert(MtkUfsBuildQueryDescriptorRequest(&Ucd,0,UFS_QUERY_DESC_IDN_UNIT,8,0,255)==EFI_INVALID_PARAMETER);
 assert(MtkUfsBuildQueryDescriptorRequest(&Ucd,0,0x55,0,0,255)==EFI_UNSUPPORTED);
 assert(MtkUfsBuildQueryDescriptorRequest(&Ucd,0,UFS_QUERY_DESC_IDN_DEVICE,1,0,255)==EFI_INVALID_PARAMETER);
 assert(MtkUfsBuildQueryDescriptorRequest(&Ucd,0,UFS_QUERY_DESC_IDN_UNIT,2,1,255)==EFI_INVALID_PARAMETER);
 assert(MtkUfsBuildQueryDescriptorRequest(&Ucd,0,UFS_QUERY_DESC_IDN_UNIT,2,0,1)==EFI_INVALID_PARAMETER);

 ZeroMem(&Ucd,sizeof(Ucd));
 Rsp=(UFS_QUERY_UPIU *)Ucd.Response;
 Rsp->Header.TransactionType=UFS_UPIU_TRANSACTION_QUERY_RSP;
 Rsp->Header.Lun=0;Rsp->Header.TaskTag=7;Rsp->Header.CommandSetType=0;
 Rsp->Header.QueryFunction=1;Rsp->Header.Response=UFS_QUERY_RESULT_SUCCESS;
 Rsp->Header.DataSegmentLength=Be16(0x23);
 Rsp->Opcode=UFS_UPIU_QUERY_OPCODE_READ_DESC;Rsp->Idn=UFS_QUERY_DESC_IDN_UNIT;Rsp->Index=2;Rsp->Selector=0;
 Rsp->Length=Be16(255);
 Ucd.Response[32]=0x23;Ucd.Response[33]=UFS_QUERY_DESC_IDN_UNIT;Ucd.Response[34]=2;
 Ucd.Response[35]=1;Ucd.Response[36]=0;Ucd.Response[37]=0;Ucd.Response[38]=32;
 assert(MtkUfsParseQueryDescriptorResponse(&Ucd,7,UFS_QUERY_DESC_IDN_UNIT,2,0,Out,sizeof(Out),&OutLen)==EFI_SUCCESS);
 assert(OutLen==0x23&&Out[0]==0x23&&Out[1]==UFS_QUERY_DESC_IDN_UNIT&&Out[2]==2);

 Rsp->Header.TransactionType=0;assert(MtkUfsParseQueryDescriptorResponse(&Ucd,7,2,2,0,Out,sizeof(Out),&OutLen)==EFI_DEVICE_ERROR);
 Rsp->Header.TransactionType=UFS_UPIU_TRANSACTION_QUERY_RSP;Rsp->Header.TaskTag=6;
 assert(MtkUfsParseQueryDescriptorResponse(&Ucd,7,2,2,0,Out,sizeof(Out),&OutLen)==EFI_DEVICE_ERROR);
 Rsp->Header.TaskTag=7;Rsp->Header.Response=UFS_QUERY_RESULT_INVALID_IDN;
 assert(MtkUfsParseQueryDescriptorResponse(&Ucd,7,2,2,0,Out,sizeof(Out),&OutLen)==EFI_UNSUPPORTED);
 Rsp->Header.Response=0xF9;
 assert(MtkUfsParseQueryDescriptorResponse(&Ucd,7,2,2,0,Out,sizeof(Out),&OutLen)==EFI_DEVICE_ERROR);
 Rsp->Header.Response=0;Rsp->Header.DataSegmentLength=Be16(0x23);Rsp->Length=Be16(0x10);
 assert(MtkUfsParseQueryDescriptorResponse(&Ucd,7,2,2,0,Out,sizeof(Out),&OutLen)==EFI_BAD_BUFFER_SIZE);
 Rsp->Length=Be16(255);Ucd.Response[32]=0x40;
 assert(MtkUfsParseQueryDescriptorResponse(&Ucd,7,2,2,0,Out,sizeof(Out),&OutLen)==EFI_BAD_BUFFER_SIZE);
 Ucd.Response[32]=0x23;Ucd.Response[33]=0x07;
 assert(MtkUfsParseQueryDescriptorResponse(&Ucd,7,2,2,0,Out,sizeof(Out),&OutLen)==EFI_INVALID_PARAMETER);
 Ucd.Response[33]=2;Ucd.Response[34]=1;
 assert(MtkUfsParseQueryDescriptorResponse(&Ucd,7,2,2,0,Out,sizeof(Out),&OutLen)==EFI_INVALID_PARAMETER);
 puts("PASS: UFS Query READ_DESC request/response builder and validator");
 return 0;
}
