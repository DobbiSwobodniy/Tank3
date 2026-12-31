#ifndef MTK_UFS_UPIU_H
#define MTK_UFS_UPIU_H
#include <Uefi.h>
#pragma pack(push, 1)
typedef struct {
  UINT8 TransactionType; UINT8 Flags; UINT8 Lun; UINT8 TaskTag;
  UINT8 CommandSetType; UINT8 QueryFunction; UINT8 Response; UINT8 Status;
  UINT8 EhsLength; UINT8 DeviceInformation; UINT16 DataSegmentLength;
} UFS_UPIU_HEADER;
typedef struct {
  UFS_UPIU_HEADER Header; UINT32 ExpectedDataTransferLength; UINT8 Cdb[16];
} UFS_COMMAND_UPIU;
typedef struct {
  UFS_UPIU_HEADER Header;
  UINT8 Opcode; UINT8 Idn; UINT8 Index; UINT8 Selector;
  UINT16 ReservedOsf; UINT16 Length; UINT32 Value; UINT32 Reserved[2];
} UFS_QUERY_UPIU;
typedef struct {
  UINT32 DataBaseAddress; UINT32 DataBaseAddressUpper; UINT32 Reserved; UINT32 DataByteCount;
} UFS_PRDT_ENTRY;
typedef struct {
  UINT32 Header; UINT32 Ocs; UINT32 Reserved[2]; UINT32 UcdBase; UINT32 UcdBaseUpper;
  UINT16 ResponseUpiuOffset; UINT16 ResponseUpiuLength; UINT16 PrdtOffset; UINT16 PrdtLength;
} UFS_UTRD;
#pragma pack(pop)
#define UFS_UPIU_TRANSACTION_COMMAND 0x01
#define UFS_UPIU_TRANSACTION_RESPONSE 0x21
#define UFS_UPIU_TRANSACTION_QUERY_REQ 0x16
#define UFS_UPIU_TRANSACTION_QUERY_RSP 0x36
#define UFS_UPIU_QUERY_FUNC_STANDARD_READ 0x01
#define UFS_UPIU_QUERY_OPCODE_READ_DESC 0x01
#define UFS_QUERY_RESULT_SUCCESS 0x00
#define UFS_QUERY_RESULT_INVALID_IDN 0xFD
#define UFS_QUERY_DESC_IDN_DEVICE 0x00
#define UFS_QUERY_DESC_IDN_UNIT 0x02
#define UFS_QUERY_DESC_IDN_GEOMETRY 0x07
STATIC_ASSERT(sizeof(UFS_UPIU_HEADER) == 12, "UPIU header size");
STATIC_ASSERT(sizeof(UFS_COMMAND_UPIU) == 32, "Command UPIU size");
STATIC_ASSERT(sizeof(UFS_QUERY_UPIU) == 32, "Query UPIU size");
STATIC_ASSERT(sizeof(UFS_PRDT_ENTRY) == 16, "PRDT entry size");
STATIC_ASSERT(sizeof(UFS_UTRD) == 32, "UTRD size");
STATIC_ASSERT(OFFSET_OF(UFS_UTRD, ResponseUpiuOffset) == 24, "UTRD DW6 response offset");
STATIC_ASSERT(OFFSET_OF(UFS_UTRD, ResponseUpiuLength) == 26, "UTRD DW6 response length");
STATIC_ASSERT(OFFSET_OF(UFS_UTRD, PrdtOffset) == 28, "UTRD DW7 PRDT offset");
STATIC_ASSERT(OFFSET_OF(UFS_UTRD, PrdtLength) == 30, "UTRD DW7 PRDT length");
STATIC_ASSERT(OFFSET_OF(UFS_COMMAND_UPIU, ExpectedDataTransferLength) == 12, "Expected length offset");
STATIC_ASSERT(OFFSET_OF(UFS_COMMAND_UPIU, Cdb) == 16, "CDB offset");
#endif
