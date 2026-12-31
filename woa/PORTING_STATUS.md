# Tank 3 Pro — Windows 11 ARM64 port status

Target: Unihertz Tank 3 Pro / TANK_3 / MT6895 (Dimensity 8200), Windows 11 ARM64 from internal UFS, using Android 16 stock firmware as the hardware-description source.

## Repository integration

- Branch: tank3pro-woa-port
- vendor/Mu-MediaTek: MediaTek Project Mu / EDK2, pinned to 1e5dde07dc7a011dc3f4e35e9819f187b165c3d1.
- vendor/MediaTek-WOA-Drivers: Windows ARM64 drivers, pinned to 63eda3ae12957cd1ef4f3242bb6bd9ee18ff3682.
- Submodules preserve upstream history and licenses. TANK_3 board-specific code stays here.

## Verified static hardware data

- UFSHCI /soc/ufshci@112b0000, compatible mediatek,mt8183-ufshci, MMIO 0x112B0000 + 0x2300.
- GICv3 tuple <0 0x89 0x4 0> resolves to SPI INTID 137 / GSIV 169; ACPI routing and live interrupt delivery are untested.
- Ten clock references, three reset references and three supply references are extracted from the Tank 3 Pro DTB.
- /soc/dma-ranges describes identity translation over 64 GiB; UFS has no explicit iommus binding and no dma-coherent property. Runtime SMMU/bus translation and cache behavior remain unproven.
- Android 16 scatter maps LU0 to preloader, LU1 to preloader_backup, and LU2 to 73 user/Android partition entries. Live descriptors and capacity still need verification.

## Source baseline

Latest user-provided baseline: Tank3ProWoA_source_v1.13.zip, SHA-256 c4a934cdaabce1c9fa3b7eb2c6b25f9b380b23c00f7c2636de352b03645c40e1. Its full static audit suite, host tests and AArch64 object compilation passed in this session. This is not a complete EDK2 build or a phone test.

## Current development increment

A guarded identity-DMA backend is packaged as EDK2 library class MtkUfsDmaIdentityBackendLib under woa/device/TANK_3/edk2/Tank3ProPkg/Drivers/MtkUfsDmaIdentityBackend. Its UFS_DMA_MAPPING_OPS type and callback signature match the v1.13 mapper. It refuses mapping unless PcdMtkUfsIdentityDmaVerified=TRUE, checks page alignment and the full 64-GiB aperture, and tracks map/unmap tokens. The PCD default is FALSE.

Host tests and an AArch64 object compile passed. The library is not yet mapped into the platform DSC or linked into MtkUfsDxe; it is not enabled for hardware and is not an SMMU driver.

## Remaining blockers

1. Recover matching Android 16 vendor-kernel source for UFS, PHY, clocks, resets and SCPSYS.
2. Prove UFS0 MTCMOS/RTFF and PMIC regulator sequence.
3. Prove runtime SMMU/bus DMA translation and cache coherency before enabling identity mapping.
4. Map the new library into the platform DSC and connect it to the v1.13 UFS DMA mapper; keep UTRL doorbell disabled until then.
5. Build the complete EDK2 platform, validate ACPI/MADT and run read-only UFS enumeration.
6. Port/test the MT6895 Storport miniport against actual Tank 3 Pro resources and live LUN layout.

No TANK_3 UEFI image or Windows storage driver has been built or hardware-tested yet.
