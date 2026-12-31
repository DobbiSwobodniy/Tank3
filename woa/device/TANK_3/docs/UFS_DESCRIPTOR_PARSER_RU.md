# UFS descriptor parser

The read-only descriptor parser is in Drivers/MtkUfsDxe/MtkUfsDesc.c. Its offsets were cross-checked against the standard Linux UFS descriptor definitions in include/ufs/ufs.h.

It parses:
- Device descriptor: device type, number of standard LUs, number of well-known LUs and UFS specification version.
- Unit descriptor: unit index, enable bit, boot-LUN ID, write-protect field, queue depth, memory type, data reliability, logical block-size exponent, 64-bit big-endian logical block count and provisioning type.
- Geometry descriptor: raw 64-bit device-capacity field and maximum LU count.

For a Unit descriptor, logical block size is 1 << bLogicalBlockSize; logical block count is an 8-byte big-endian value at offset 0x0B. Capacity is calculated with overflow checking. The parser accepts block-size exponents 9 through 16 and validates descriptor IDN, descriptor length and requested LU index.

The parser has synthetic host tests and an AArch64 compile check. It is not yet connected to a UFS Query UPIU transport; no descriptor has been read from the physical Tank 3 Pro. Do not treat the synthetic test values as actual device capacity or block size.
