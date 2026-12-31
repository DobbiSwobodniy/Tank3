# UFS Query READ_DESC transport helper

MtkUfsQuery.c builds a standard UFS Query READ_DESC request in the 32-byte command UPIU and validates a Query Response. The wire layout was cross-checked against the Linux UFS UPIU definitions and the ufshcd device-management request path.

Request fields:
- Transaction type 0x16 (QUERY_REQ).
- LUN 0 for the device-management request.
- Task tag from the selected UTRL slot.
- Query function 0x01 (standard read request).
- Command-set-type remains zero for Query UPIUs.
- OSF opcode 0x01 (READ_DESC), descriptor IDN/index/selector, and big-endian requested length.
- No PRDT is used for READ_DESC. The descriptor data segment is returned after the 32-byte Query Response UPIU in the UCD response area.

Response validation checks transaction type 0x36, LUN/tag/query-function, Query result code, echoed opcode/IDN/index/selector, data-segment bounds, returned length and descriptor header. It copies only the descriptor's declared bLength bytes. The descriptor parser can then decode the Device, Unit or Geometry descriptor.

Host tests cover request packing, response parsing, invalid IDN, tag mismatch, malformed lengths and descriptor-index checks. AArch64 cross-compilation is included.

This is still a pure builder/parser. It is not connected to UTRL doorbell submission, no Query command has been sent to the physical phone, and no real LU descriptor/capacity has been read. UTRL submission remains disabled.
