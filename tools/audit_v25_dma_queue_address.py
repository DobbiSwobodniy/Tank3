#!/usr/bin/env python3
from pathlib import Path
import re
root=Path(__file__).resolve().parents[1]
src=(root/"woa/device/TANK_3/edk2/Tank3ProPkg/Drivers/MtkUfsDxe/MtkUfsDxe.c").read_text()
m=re.search(r"UfsConfigureUtrl\s*\([^)]*\)\s*\{(.*?)\n\}",src,re.S)
assert m, "UfsConfigureUtrl function not found"
body=m.group(1)
assert "!P->Utrl.Mapped" in body, "UTRL must have a live mapping token"
assert "!P->Utrl.DeviceAddressValid" in body, "UTRL must require a validated device address"
assert "P->Utrl.DeviceAddress" in body, "UTRL base must use controller-visible address"
assert "P->Utrl.Base" not in body, "EFI physical allocation address must not be written to UTRL"
entry=(root/"woa/device/TANK_3/edk2/Tank3ProPkg/Drivers/MtkUfsDxe/MtkUfsDxeEntry.c").read_text()
assert "return EFI_UNSUPPORTED" in entry and "Mmio" not in entry, "DXE entry must remain inert"
scsi=re.search(r"UfsExecScsi\s*\([^)]*\)\s*\{(.*?)\n\}",src,re.S)
assert scsi and "return EFI_UNSUPPORTED" in scsi.group(1), "SCSI submission must remain disabled"
dec=(root/"woa/device/TANK_3/edk2/Tank3ProPkg/Tank3ProPkg.dec").read_text()
assert "PcdMtkUfsHcBase|0x0" in dec and "PcdMtkUfsHcSize|0x0" in dec, "UFS MMIO must default disabled"
print("PASS: UTRL requires mapped controller-visible DMA address; DXE/SCSI remain inert")
