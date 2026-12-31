# Tank 3 Pro — Windows 11 ARM64 port status

Target: Unihertz Tank 3 Pro / TANK_3 / MT6895 (Dimensity 8200), Windows 11 ARM64 from internal UFS, using the installed Android 16 firmware as the primary source of hardware facts.

## Repository integration

- Branch: tank3pro-woa-port
- vendor/Mu-MediaTek: MediaTek Project Mu / EDK2, pinned to 1e5dde07dc7a011dc3f4e35e9819f187b165c3d1.
- vendor/MediaTek-WOA-Drivers: Windows ARM64 drivers, pinned to 63eda3ae12957cd1ef4f3242bb6bd9ee18ff3682.
- vendor/OBLUE-MT6895-Common: OBLUE MT6895 family device-tree/build reference, pinned to 13d7d1a3229e9bfb47fe7814b7254b2eca91233a.
- vendor/OBLUE-TANK3-Device: OBLUE Tank 3 product configuration, pinned to 0313d5ce19e4bf2ba71e00aac2827928547bbd71.
- OBLUE Tank 3 family kernel reference: android_kernel_oblue_mt6895, branch lineage-20, commit 7c10c226b39e45b7fb1d81e9552037caaa999e99 (Linux 5.10.198). Not added as a submodule because it is a very large source repository and is not the exact current Android 16 kernel.
- All source submodules are pinned to immutable commits. TANK_3 board-specific code stays here.

## Verified static hardware data

- UFSHCI /soc/ufshci@112b0000, compatible mediatek,mt8183-ufshci, MMIO 0x112B0000 + 0x2300.
- GICv3 tuple <0 0x89 0x4 0> resolves to SPI INTID 137 / GSIV 169; ACPI routing and live interrupt delivery are untested.
- Ten clock references, three reset references and three supply references are present in the Tank 3 family DTS and the Android 16 DTB audit.
- OBLUE DTS names the clocks, UFS0_SHUTDOWN power domain, VEMC/VUFS12/VUFS18 supplies, and unipro_rst/crypto_rst/hci_rst resets.
- No iommus or dma-coherent property is declared on the OBLUE UFS node. Runtime SMMU/bus translation and cache behavior remain unproven.
- Android 16 scatter maps LU0 to preloader, LU1 to preloader_backup, and LU2 to 73 user/Android partition entries. Live descriptors and capacity still need verification.

## Source baseline

Latest user-provided project baseline known from prior work: Tank3ProWoA_source_v1.13.zip, SHA-256 c4a934cdaabce1c9fa3b7eb2c6b25f9b380b23c00f7c2636de352b03645c40e1. The source archive is not currently present in the repository tree, so the exact v1.13 source-to-driver integration still needs a fresh repository/source comparison.

Current installed Android 16 kernel release recorded in the separate device audit is 6.12.81. The public OBLUE Tank 3 family kernel branch is Linux 5.10.198; its common-tree README explicitly excludes the TANK X 6.12 / Android 16 platform. Treat it as a family hardware reference only, not the matching Android 16 source.

## Current development increments

1. MtkUfsDmaIdentityBackendLib is packaged as an EDK2 library class. It refuses mapping unless PcdMtkUfsIdentityDmaVerified=TRUE, checks page alignment and the full 64-GiB aperture, and tracks map/unmap tokens. The PCD default is FALSE. It is not an SMMU driver and is not wired into MtkUfsDxe.
2. Tank3UfsProbeDxe is a read-only UFSHCI diagnostic DXE driver. It records CAP/VER/HCS/HCE, interrupt state, UTRL/UTMRL registers, XOUFS_CTRL and REFCLK_CTRL. It does not write registers, allocate DMA, ring doorbells or issue UFS commands. It must only run when UFS0 is known powered and the MMIO aperture is accessible; a read from a power-gated block can still stall/fault.
3. Host test added for the probe: it checks that exactly the expected 16 MMIO reads occur. The AArch64 cross-compile script now compiles both the DMA backend and the probe.

The DMA host tests and AArch64 DMA object compile passed in the prior work session. The new probe host test passed locally, and the probe compiles to an AArch64 object. This is not a complete EDK2 build or a phone test.

## Remaining blockers

1. Identify the exact matching Android 16 6.12.81 vendor-kernel source and DTB; do not assume the public 5.10.198 branch is equivalent.
2. Prove UFS0 MTCMOS/RTFF, clock mux/gates, PHY state and PMIC regulator sequence.
3. Prove runtime SMMU/bus DMA translation and cache coherency before enabling identity mapping.
4. Integrate the guarded backend with the actual UFS controller mapper and complete platform DSC, keeping DMA disabled until proven.
5. Build the complete EDK2 platform and run the read-only UFS probe on hardware.
6. Validate ACPI/MADT and only then attempt read-only UFS enumeration.
7. Port/test the MT6895 Storport miniport against actual Tank 3 Pro resources and live LUN layout.

No TANK_3 UEFI image or Windows storage driver has been built or hardware-tested yet.
