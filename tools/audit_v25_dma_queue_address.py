#!/usr/bin/env python3
from pathlib import Path
import re
root=Path(__file__).resolve().parents[1]
src=(root/"woa/device/TANK_3/edk2/Tank3ProPkg/Drivers/MtkUfsDxe/MtkUfsDxe.c").read_text()
m=re.search(r"UfsConfigureUtrl\s*\([^)]*\)\s*\{(.*?)\n\}",src,re.S)
assert m
body=m.group(1)
assert "!P->Utrl.Mapped" in body and "!P->Utrl.DeviceAddressValid" in body
assert "P->Utrl.DeviceAddress" in body and "P->Utrl.Base" not in body
entry=(root/"woa/device/TANK_3/edk2/Tank3ProPkg/Drivers/MtkUfsDxe/MtkUfsDxeEntry.c").read_text()
assert "MtkUfsSipBuildArgs" in entry and "ArmCallSmc" not in entry
assert "return EFI_UNSUPPORTED" in entry and "Mmio" not in entry
scsi=re.search(r"UfsExecScsi\s*\([^)]*\)\s*\{(.*?)\n\}",src,re.S)
assert scsi and "return EFI_UNSUPPORTED" in scsi.group(1)
dec=(root/"woa/device/TANK_3/edk2/Tank3ProPkg/Tank3ProPkg.dec").read_text()
assert "PcdMtkUfsHcBase|0x0" in dec and "PcdMtkUfsHcSize|0x0" in dec
assert "PcdMtkUfsAllowSipCalls|FALSE" in dec
sipinf=(root/"woa/device/TANK_3/edk2/Tank3ProPkg/Library/MtkUfsSipLib/MtkUfsSipLib.inf").read_text()
assert "gTank3ProPkgTokenSpaceGuid.PcdMtkUfsAllowSipCalls" in sipinf
desc=(root/"woa/device/TANK_3/edk2/Tank3ProPkg/Drivers/MtkUfsDxe/MtkUfsDesc.c").read_text()
assert "UFS_UNIT_DESC_BLOCK_COUNT" in desc and "MtkUfsReadBe64" in desc
assert "BlockSizeExponent" in desc and "MAX_UINT64/BlockSizeBytes" in desc
query=(root/"woa/device/TANK_3/edk2/Tank3ProPkg/Drivers/MtkUfsDxe/MtkUfsQuery.c").read_text()
assert "UFS_UPIU_TRANSACTION_QUERY_REQ" in query and "UFS_UPIU_TRANSACTION_QUERY_RSP" in query
assert "ResponseBuffer+sizeof(UFS_QUERY_UPIU)" in query and "ExpectedTag" in query
assert "UFS_UPIU_QUERY_FUNC_STANDARD_READ" in query
print("PASS: UTRL DMA address, inert DXE/SMC gate, UFS descriptor and Query UPIU audits")
