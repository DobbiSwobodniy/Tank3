# Tank3 Android device-tree source discovery for WoA

## Confirmed device-family source

Repository: https://github.com/8849-TANK3-Development/android_device_oblue_mt6895-common
Branch: `lineage-20`
Pinned revision: `13d7d1a3229e9bfb47fe7814b7254b2eca91233a`

The repository identifies OBLUE as the creator/developer of Unihertz and 8849. Its README states that the device DTB and DTBO source files live in the kernel tree, not this Android device-tree repository:

- SoC DTB source: `arch/arm64/boot/dts/oblue/mediatek/mt6895.dts`
- Tank3 overlay source: `arch/arm64/boot/dts/oblue/mediatek/tank3.dts`
- DTB build gate: `CONFIG_ARCH_MEDIATEK`
- DTBO build gate: `MACH_TANK3`
- Required kernel config: `tank3_defconfig`, described as `gki_defconfig` plus `CONFIG_ARCH_MEDIATEK=y` and `CONFIG_MACH_TANK3=y`.

The README records the factory DTB image as a MediaTek DT table, not a bare concatenation:
- magic `0xd7b7ab1e`;
- total size 318,837 bytes;
- header size 32 bytes;
- one entry, DTB size 318,773 bytes at offset 64.

It also states that the factory DTBO partition is a plain overlay FDT beginning with `d00dfeed`.

## Tank3 board configuration facts

The pinned `BoardConfigCommon.mk` specifies:
- ARM64, Cortex-A76 runtime CPU variant;
- GKI kernel source path `kernel/oblue/mt6895`;
- `tank3_defconfig`;
- boot header v4;
- 4096-byte kernel page size;
- boot and vendor_boot partition sizes of 64 MiB;
- DTBO partition size of 32 MiB;
- metadata partition enabled;
- dynamic super partition size 9,663,676,416 bytes.

These are Android build configuration facts. They do not prove the exact UFS interrupt, clocks, resets, SMMU stream ID or DMA aperture required for UEFI.

## Consequence for UFS port

This gives us a much better route to the exact Tank3 device description: recover or obtain the kernel source referenced as `kernel/oblue/mt6895`, then inspect the two named DTS files and their included MT6895 SoC DTSI/provider definitions. The common device-tree repository itself does not contain those source files.

The current publicly discoverable organization repository name for the kernel was not confirmed during this audit. Do not invent a repository URL or substitute a Xiaomi kernel tree and label it Tank3 source. Until the exact kernel source is located or the Android 16 DTB is extracted from the user's stock vendor_boot, keep all clock/power/reset/IRQ/DMA fields marked unverified.

## Immediate extraction target

The stock Android 16 `vendor_boot.img` previously audited for Tank3 contains a DTB container of 335,703 bytes. Extract its FDT entry, decode it with `dtc`/libfdt, and preserve the complete node ancestry and phandles for:
- `ufs` / `ufshci` controller;
- `clocks`, `clock-names`, `assigned-clocks`, `assigned-clock-parents`;
- `power-domains`;
- `resets`;
- `interrupts` / `interrupt-parent`;
- `iommus`, `dma-ranges`, `memory-region`.

Do not reduce this to the UFS node's `reg` property alone. Provider phandles and parent-domain definitions are necessary to build a correct DXE handoff.

## Sources

- Pinned common device tree: https://github.com/8849-TANK3-Development/android_device_oblue_mt6895-common/tree/13d7d1a3229e9bfb47fe7814b7254b2eca91233a
- README: https://github.com/8849-TANK3-Development/android_device_oblue_mt6895-common/blob/13d7d1a3229e9bfb47fe7814b7254b2eca91233a/README.md
- BoardConfig: https://github.com/8849-TANK3-Development/android_device_oblue_mt6895-common/blob/13d7d1a3229e9bfb47fe7814b7254b2eca91233a/BoardConfigCommon.mk
- Tank3 device tree: https://github.com/8849-TANK3-Development/android_device_oblue_TANK3
