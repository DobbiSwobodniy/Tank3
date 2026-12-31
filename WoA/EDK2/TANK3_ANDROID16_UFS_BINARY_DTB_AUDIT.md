# Android 16 binary DTB audit — Tank3 UFS

## Exact input used

Library file: `vendor_boot.img` at `/Tank 3 Pro Android 16 TWRP/vendor_boot.img`
- File size: 67,108,864 bytes (64 MiB)
- Vendor boot header: version 4, page size 4096
- DTB container: MediaTek DT table, magic `0xd7b7ab1e`
- DTB table total size: 335,703 bytes
- DTB entry: size 335,639 bytes, offset 64
- Extracted FDT magic: `0xd00dfeed`
- SHA-256 of DTB table container: `9cda1f14e2285099852bc8e855a331ec1de04cd7deccdb68824ef07d616a9850`
- SHA-256 of contained FDT blob: `cfd9ffae6aff6cf0908e9b5af95e0f45aec643d2846709c2a9f6b4889c12fde5`

The binary was parsed directly from the Library copy. This is the Android 16 binary, not a reconstruction from the older LineageOS DTS.

## Exact Android 16 UFS node

Path: `/soc/ufshci@112b0000`

| Property | Actual binary value |
|---|---|
| compatible | `mediatek,mt8183-ufshci` |
| reg | `<0 0x112b0000 0 0x2300>` |
| interrupts | `<0 137 4 0>` = GIC SPI 137, level-high |
| clocks | AO phandle `0x21` IDs 0–5; PDN phandle `0x20` IDs 0–1; TOPCKGEN phandle `0x25` IDs 0x31 and 0x32 |
| clock-names | `phy_tx_sym`, `phy_rx_sym0`, `phy_rx_sym1`, `unipro_sys`, `unipro_sap`, `phy_sap`, `ufs_ck`, `ufs_fde_ck`, `ufs_fde`, `ufs` |
| resets | AO reset phandle `0xd5` ID 0; PDN reset phandle `0xd6` IDs 0 and 1 |
| reset-names | `unipro_rst`, `crypto_rst`, `hci_rst` |
| supplies | `vcc`, `vccq`, `vccq2` |
| extra flags | `mediatek,ufs-rtff-mtcmos`, `mediatek,ufs-disable-mcq` |

GIC SPI 137 maps to GIC INTID / GSIV 169 (SPI + 32), level-high. The final ACPI descriptor still needs cross-check against the target firmware's ACPI GIC routing.

## Critical Android 16 vs pinned DTS difference

The pinned Tank3 source DTS at commit `7c10c226b39e45b7fb1d81e9552037caaa999e99` includes:

`power-domains = <&scpsys MT6895_POWER_DOMAIN_UFS0_SHUTDOWN>;`

The exact Android 16 binary UFS node **does not contain `power-domains`**. Instead it contains the boolean flag `mediatek,ufs-rtff-mtcmos`. The binary also contains `mediatek,ufs-disable-mcq`, absent from the source DTS version audited above.

Therefore:
- Do not claim Android 16 exposes the UFS0 shutdown domain through this node's standard `power-domains` property.
- Do not use the LineageOS DTS power-domain property as the Android 16 ACPI power-resource contract.
- Treat the RTFF MTCMOS flag as evidence that the vendor stack delegates MTCMOS power control through a secure firmware interface; its precise firmware contract must be respected.
- MCQ is explicitly disabled in Android 16. The Windows miniport should use the legacy UTP transfer request/response lists only; do not advertise or enable MCQ.

## RTFF MTCMOS secure-interface research

A MediaTek UFS vendor driver implementation in `MinatiScape/mediatek_kernel_device_modules` uses:
- UFS SiP service `MTK_SIP_SMC_CMD(0x276)` (normally `0xC2000276`);
- `UFS_MTK_SIP_MTCMOS_CTRL = BIT(9)` (subcommand `0x200`);
- argument `op=1` for the power-on path and `op=0` for the restore/power-off path.

Its UFS initialization sequence performs PHY power-on, then (when RTFF MTCMOS is set) a restore call followed by MTCMOS power-on, then clock setup. Runtime resume powers MTCMOS on before the PHY/controller resume; runtime suspend powers it off after controller suspend.

This is evidence of how the Linux vendor stack uses the flag, **not permission to issue the SMC from DXE**. UEFI execution level, SMC availability, return codes, state ownership and the exact Tank3 ATF implementation still need validation. The generic Mu-MediaTek DXE's device-reset subcommand (`0x2`) is a different SMC subcommand; do not confuse reset with MTCMOS power control.

## What this changes in the WoA implementation

1. Keep all UFSHCI MMIO and DMA disabled until the bootloader/secure-firmware handoff is established.
2. Model RTFF MTCMOS as a secure-firmware-controlled dependency, not as a guessed direct SCPSYS register write.
3. Do not copy the pinned source DTS `power-domains` field into Android 16 ACPI without understanding the RTFF firmware contract.
4. Force MCQ off. Initial Windows I/O must use legacy UTP transfer lists with queue depth one.
5. Keep the candidate GSIV 169 and level-high trigger, pending ACPI GIC-table cross-check.

## Source references

- Exact binary input: Library `/Tank 3 Pro Android 16 TWRP/vendor_boot.img`
- Tank3 kernel DTS baseline: https://github.com/8849-TANK3-Development/android_kernel_oblue_mt6895/blob/7c10c226b39e45b7fb1d81e9552037caaa999e99/arch/arm64/boot/dts/oblue/mediatek/mt6895.dts
- MediaTek UFS SiP header: https://github.com/MinatiScape/mediatek_kernel_device_modules/blob/d6830603e2db67834f018c267119c8668c7ffdce/drivers/ufs/ufs-mediatek-sip.h
- MediaTek UFS vendor driver example: https://github.com/MinatiScape/mediatek_kernel_device_modules/blob/bsp-duchamp-u-oss/drivers/ufs/ufs-mediatek.c
- MT6895 UFS clock/reset patch: https://lkml.rescloud.iu.edu/2612.0/19312.html


The binary UFS node also contains `bootmode = <0x4e>`. This is recorded as raw evidence only; its interpretation is not yet used by the WoA driver.

The parser source added to the repository is `WoA/EDK2/tools/inspect_tank3_ufs_dtb.py`. The UFS probe CI now downloads the same release asset and asserts the exact resource, interrupt, absent power-domain property and RTFF/MCQ flags.
