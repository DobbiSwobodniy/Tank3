#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "Include/MtkUfsDma.h"
static unsigned gWriteBack, gWriteBackInvalidate, gInvalidate, gFence;
VOID *WriteBackDataCacheRange(VOID *Address, UINTN Length) { (void)Length; ++gWriteBack; return Address; }
VOID *WriteBackInvalidateDataCacheRange(VOID *Address, UINTN Length) { (void)Length; ++gWriteBackInvalidate; return Address; }
VOID *InvalidateDataCacheRange(VOID *Address, UINTN Length) { (void)Length; ++gInvalidate; return Address; }
VOID MemoryFence(VOID) { ++gFence; }
#define CHECK(x) do { if (!(x)) { fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #x); return 1; } } while (0)
int main(void)
{
  UFS_COMMAND_DESCRIPTOR Ucd; UFS_UTRD Utrd;
  UINT8 Cdb[10]={0x28,0,0,0,0,1,0,0,1,0}; const UINT8 *Raw;
  CHECK(sizeof(UFS_COMMAND_DESCRIPTOR)==1280);
  CHECK(OFFSET_OF(UFS_COMMAND_DESCRIPTOR,Response)==512);
  CHECK(OFFSET_OF(UFS_COMMAND_DESCRIPTOR,Prdt)==1024);
  CHECK(OFFSET_OF(UFS_UTRD,ResponseUpiuOffset)==24);
  CHECK(OFFSET_OF(UFS_UTRD,ResponseUpiuLength)==26);
  CHECK(OFFSET_OF(UFS_UTRD,PrdtOffset)==28);
  CHECK(OFFSET_OF(UFS_UTRD,PrdtLength)==30);
  CHECK(UfsBuildCommandDescriptor(&Ucd,0x12345000ULL,512,0,7,Cdb,sizeof(Cdb),TRUE)==EFI_SUCCESS);
  CHECK(Ucd.Command.Header.TransactionType==0x01);
  CHECK(Ucd.Command.Header.Flags==0x20);
  CHECK(Ucd.Command.Header.TaskTag==7);
  Raw=(const UINT8 *)&Ucd;
  CHECK(Raw[12]==0 && Raw[13]==0 && Raw[14]==2 && Raw[15]==0);
  CHECK(Ucd.Prdt[0].DataBaseAddress==0x12345000U);
  CHECK(Ucd.Prdt[0].DataByteCount==511U);
  CHECK(UfsBuildCommandDescriptor(&Ucd,0x20000000ULL,0x40004,0,1,Cdb,sizeof(Cdb),FALSE)==EFI_SUCCESS);
  CHECK(Ucd.Prdt[0].DataByteCount==0x3ffffU);
  CHECK(Ucd.Prdt[1].DataBaseAddress==0x20040000U);
  CHECK(Ucd.Prdt[1].DataByteCount==3U);
  CHECK(Ucd.Command.Header.Flags==0x40);
  CHECK(UfsBuildCommandDescriptor(&Ucd,0x1000,3,0,0,Cdb,sizeof(Cdb),TRUE)==EFI_INVALID_PARAMETER);
  CHECK(UfsBuildCommandDescriptor(&Ucd,0x1001,4,0,0,Cdb,sizeof(Cdb),TRUE)==EFI_INVALID_PARAMETER);
  CHECK(UfsBuildCommandDescriptor(&Ucd,UINT64_MAX-3,8,0,0,Cdb,sizeof(Cdb),TRUE)==EFI_INVALID_PARAMETER);
  CHECK(UfsBuildCommandDescriptor(&Ucd,0x1000,0x400001,0,0,Cdb,sizeof(Cdb),TRUE)==EFI_INVALID_PARAMETER);
  CHECK(UfsBuildCommandDescriptor(&Ucd,0,0,0,0,Cdb,sizeof(Cdb),TRUE)==EFI_SUCCESS);
  CHECK(Ucd.Command.Header.Flags==0);
  CHECK(UfsBuildCommandDescriptor(&Ucd,0,0,0,0,Cdb,sizeof(Cdb),FALSE)==EFI_SUCCESS);
  CHECK(Ucd.Command.Header.Flags==0);
  CHECK(UfsBuildCommandDescriptor(&Ucd,UFS_DMA_APERTURE_SIZE-4,4,0,0,Cdb,sizeof(Cdb),TRUE)==EFI_SUCCESS);
  CHECK(UfsBuildCommandDescriptor(&Ucd,UFS_DMA_APERTURE_SIZE-4,8,0,0,Cdb,sizeof(Cdb),TRUE)==EFI_INVALID_PARAMETER);
  CHECK(UfsBuildCommandDescriptor(&Ucd,UFS_DMA_APERTURE_SIZE,4,0,0,Cdb,sizeof(Cdb),TRUE)==EFI_INVALID_PARAMETER);
  CHECK(UfsBuildUtrd(&Utrd,0x0000000a34560080ULL,2)==EFI_SUCCESS);
  CHECK(Utrd.UcdBase==0x34560080U);
  CHECK(Utrd.UcdBaseUpper==0x0000000aU);
  CHECK(Utrd.ResponseUpiuLength==128U);
  CHECK(Utrd.ResponseUpiuOffset==128U);
  CHECK(Utrd.PrdtLength==2U);
  CHECK(Utrd.PrdtOffset==256U);
  CHECK(((const UINT32 *)&Utrd)[6]==0x00800080U);
  CHECK(((const UINT32 *)&Utrd)[7]==0x00020100U);
  CHECK(UfsBuildUtrd(&Utrd,0x1001,0)==EFI_INVALID_PARAMETER);
  CHECK(UfsBuildUtrd(&Utrd,0x1080,17)==EFI_INVALID_PARAMETER);
  CHECK(UfsBuildUtrd(&Utrd,UFS_DMA_APERTURE_SIZE-1280,0)==EFI_SUCCESS);
  CHECK(UfsBuildUtrd(&Utrd,UFS_DMA_APERTURE_SIZE-1279,0)==EFI_INVALID_PARAMETER);
  CHECK(UfsBuildUtrd(&Utrd,UFS_DMA_APERTURE_SIZE,0)==EFI_INVALID_PARAMETER);
  CHECK(UfsDmaSyncForDevice(&Ucd,sizeof(Ucd),FALSE)==EFI_SUCCESS);
  CHECK(gWriteBack==1 && gWriteBackInvalidate==0);
  CHECK(UfsDmaSyncForDevice(&Ucd,sizeof(Ucd),TRUE)==EFI_SUCCESS);
  CHECK(gWriteBackInvalidate==1);
  CHECK(UfsDmaSyncForCpu(&Ucd,sizeof(Ucd),TRUE)==EFI_SUCCESS);
  CHECK(gInvalidate==1);
  CHECK(UfsDmaSyncForCpu(&Ucd,sizeof(Ucd),FALSE)==EFI_SUCCESS);
  CHECK(gInvalidate==1);
  CHECK(UfsDmaSyncForDevice(NULL,64,FALSE)==EFI_INVALID_PARAMETER);
  CHECK(UfsDmaSyncForCpu(&Ucd,0,TRUE)==EFI_INVALID_PARAMETER);
  CHECK(UfsDmaSyncForDevice((VOID *)(UINTN)(MAX_UINTN-3U),8,FALSE)==EFI_INVALID_PARAMETER);
  CHECK(gFence==4);
  puts("PASS: UCD/UTRD/PRDT host tests (all cases)");
  return 0;
}
