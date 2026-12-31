# MT6895 UFSHCI probe — stage 0

Target: Unihertz Tank 3 Pro / TANK_3 / MediaTek MT6895 (Dimensity 8200).

## Known device facts carried into this stage

- UFSHCI candidate base: `0x112B0000`
- MMIO window from Android 16 DTB analysis: `0x2300`
- UFS DT compatible reported by the device tree: `mediatek,mt8183-ufshci`
- Candidate interrupt: GSIV 169 (GIC SPI 137 + 32)
- UFS rails previously identified: `vufs18` and `vufs12`
- MTK AO / PDN control windows investigated: `0x112B8000` and `0x112BC000`; exact register bit definitions are not yet proven for MT6895.

## What this module does

This first DXE module is intentionally read-only. It checks the UEFI GCD memory map to confirm the entire candidate UFSHCI window is registered as MMIO, then reads:

| Register | Offset | Purpose |
|---|---:|---|
| CAP | 0x0000 | Standard UFSHCI capabilities |
| VER | 0x0008 | Standard UFSHCI version |
| HCS | 0x0030 | Host controller status |
| HCE | 0x0034 | Host controller enable state |
| MTK IP version | 0x2240 | MediaTek vendor IP revision |

The MediaTek vendor register offset is cross-checked against the upstream Linux `ufs-mediatek.h` definition. The DT compatible is also documented by the Linux MediaTek UFS binding.

## Safety boundary

- No writes to UFSHCI, AO, PDN, reset, clock, PMIC, or PHY registers.
- No controller enable or link startup.
- No DMA and no Block I/O protocol.
- This is not yet a Windows storage driver and cannot expose the UFS disk.
- It must be added to the platform DSC/FDF before it will be loaded by EDK2.
- A successful compile or a successful DXE load is not proof that the controller is operational.

## Next implementation stages

1. Build/load this probe and capture CAP, VER, HCS, HCE and MTK IP version from serial/debug output.
2. Confirm MT6895 AO/PDN clock and reset register offsets and bit fields from matching device source/DTS before any writes.
3. Add UFS M-PHY initialization and reference-clock sequencing.
4. Implement the SoC-specific `EDKII_UFS_HOST_CONTROLLER_PROTOCOL` provider.
5. Connect EDK2 `UfsPassThruDxe`, `ScsiBusDxe` and `ScsiDiskDxe` only after DMA mapping and link startup are validated.

## References

- Linux MediaTek UFS host driver: https://github.com/torvalds/linux/blob/master/drivers/ufs/host/ufs-mediatek.c
- Linux MediaTek UFS register definitions: https://github.com/torvalds/linux/blob/master/drivers/ufs/host/ufs-mediatek.h
- EDK2 UFS host controller protocol: https://github.com/tianocore/edk2/blob/master/MdeModulePkg/Include/Protocol/UfsHostController.h
- EDK2 discussion of SoC-specific non-PCI UFS HC drivers: https://edk2.groups.io/g/devel/topic/questions_doubts_about_ufs/80141716
