# MediaTek-WOA + OBLUE source audit for Tank 3 Pro

## Pinned upstreams

- MediaTek-WOA/Mu-MediaTek: 1e5dde07dc7a011dc3f4e35e9819f187b165c3d1
- MediaTek-WOA/MediaTek-WOA-Drivers: 63eda3ae12957cd1ef4f3242bb6bd9ee18ff3682
- OBLUE Tank 3 family kernel reference: 8849-TANK3-Development/android_kernel_oblue_mt6895, branch lineage-20, commit 7c10c226b39e45b7fb1d81e9552037caaa999e99 (Linux 5.10.198).

## EDK2 reference: MT6895Pkg

The upstream SoC package contains MtkUfsDxe, MtkUfsPassThruDxe and MtkUfsDiagDxe.

The reference MtkUfsDxe is board-dependent. Its source comments assume LK has already initialized the UFS PHY, clocks and UniPro link. It performs a MediaTek SiP device-reset call (0xC2000276), reference-clock handling and UniPro pre/post-link sequences. It uses identity DMA and cache maintenance based on the reference board's assumed IOMMU state, and constrains descriptor addresses to the 32-bit path.

Do not copy this sequence or identity-DMA assumption into TANK_3 unchanged. Tank 3 Pro has its own ten clock references, three resets, three supplies and UFS0 MTCMOS/RTFF property. Matching vendor-kernel and secure-firmware behavior must be recovered first.

## OBLUE Tank 3 family kernel cross-check

The public OBLUE source is Linux 5.10.198 on lineage-20. Its MT6895 DTS identifies UFSHCI at 0x112B0000 + 0x2300, GIC SPI 137 / GSIV 169, ten named clocks, UFS0_SHUTDOWN power domain, VEMC/VUFS12/VUFS18 supplies, and unipro_rst/crypto_rst/hci_rst resets. The UFS node has no iommus or dma-coherent property.

Its Linux UFS driver asserts HCI/crypto/UniPro resets in a defined order and coordinates reference clock and PHY/UniPro state through MediaTek-specific hooks. These are useful source references, not permission to replay the sequence from DXE.

Critical caveat: the OBLUE common device-tree README explicitly says TANK X (6.12 / Android 16) is a different platform and is not covered by this Tank 3 family source. The user's currently recorded Android 16 kernel is 6.12.81. Therefore this 5.10.198 source is a family reference, not the verified matching source for the installed Android 16 build.

## Windows reference: MT6895 Storport miniport

The upstream soc/mt6895/mtkufs/mtkufs.c is a Windows ARM64 Storport miniport. It uses ACPI ID MTKU0001, documents MMIO 0x112B0000 and GSIV 169, exposes one logical unit and forces commands to physical UFS LUN 2, and includes a virtual GPT filter/write guard plus reference-board DMA and interrupt assumptions.

Tank 3 Pro DTB independently confirms UFSHCI base/size and GIC SPI 137 / GSIV 169. Android 16 scatter maps LU0 to preloader, LU1 to preloader_backup, and LU2 to the user partition set. LU2-only visibility is a promising starting point, but live LUN descriptors, capacity, sector size and GPT geometry must be verified before enabling it. The upstream GPT filter/write guard is not imported.

## First local implementations

1. MtkUfsDmaIdentityBackendLib is an EDK2 library class whose UFS_DMA_MAPPING_OPS interface matches the v1.13 project mapper. It remains default-disabled and is not an SMMU implementation. DTB identity dma-ranges is used only as a bounds check; runtime translation must be proven separately. It is not yet mapped into the platform DSC or called by MtkUfsDxe.
2. Tank3UfsProbeDxe is a read-only UFSHCI diagnostic DXE driver. It reads CAP/VER/HCS/HCE, interrupt state, UTRL/UTMRL registers, XOUFS_CTRL and REFCLK_CTRL. It does not write MMIO, allocate DMA, ring doorbells or issue UFS commands. Run it only when UFS0 is known powered and the MMIO aperture is accessible; read-only access to a clock-gated block can still fault or stall.

## Next tasks

1. Identify the exact matching Android 16 6.12.81 vendor-kernel source and DTB; do not assume the public 5.10.198 branch is equivalent.
2. Determine whether LK leaves UFS PHY/link initialized at DXE entry and whether SiP reset/reference-clock calls are valid on TANK_3.
3. Validate UFS0 MTCMOS/RTFF, clock mux/gates, reset and PMIC sequencing.
4. Prove runtime DMA translation and cache behavior before enabling DMA submission.
5. Build the complete EDK2 platform, run the read-only UFS probe, validate ACPI resources, and only then attempt read-only UFS enumeration.
6. Adapt the MT6895 Storport miniport; test read-only enumeration before writes.

No upstream Xiaomi board-specific memory map, panel, touch, PMIC sequence or partition policy is copied. No TANK_3 UEFI image or Windows storage driver has been built or hardware-tested yet.
