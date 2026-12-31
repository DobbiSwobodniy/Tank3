# MediaTek-WOA source audit for Tank 3 Pro

Pinned upstreams:
- MediaTek-WOA/Mu-MediaTek: 1e5dde07dc7a011dc3f4e35e9819f187b165c3d1
- MediaTek-WOA/MediaTek-WOA-Drivers: 63eda3ae12957cd1ef4f3242bb6bd9ee18ff3682

Tank 3 Pro project baseline: Tank3ProWoA_source_v1.13.zip, SHA-256 c4a934cdaabce1c9fa3b7eb2c6b25f9b380b23c00f7c2636de352b03645c40e1.

## UEFI reference: MT6895Pkg

The upstream SoC package contains MtkUfsDxe, MtkUfsPassThruDxe and MtkUfsDiagDxe.

The reference MtkUfsDxe is board-dependent. Its source comments assume LK has already initialized the UFS PHY, clocks and UniPro link. It performs a MediaTek SiP device-reset call (0xC2000276), reference-clock handling and UniPro pre/post-link sequences. It uses identity DMA and cache maintenance based on the reference board's assumed IOMMU state, and constrains descriptor addresses to the 32-bit path.

Do not copy this sequence or identity-DMA assumption into TANK_3 unchanged. Tank 3 Pro has its own ten clock references, three resets, three supplies and UFS0 MTCMOS/RTFF property. Matching vendor-kernel and secure-firmware behavior must be recovered first.

## Windows reference: MT6895 Storport miniport

The upstream soc/mt6895/mtkufs/mtkufs.c is a Windows ARM64 Storport miniport. It uses ACPI ID MTKU0001, documents MMIO 0x112B0000 and GSIV 169, exposes one logical unit and forces commands to physical UFS LUN 2, and includes a virtual GPT filter/write guard plus reference-board DMA and interrupt assumptions.

Tank 3 Pro DTB independently confirms UFSHCI base/size and GIC SPI 137 / GSIV 169. Android 16 scatter maps LU0 to preloader, LU1 to preloader_backup, and LU2 to the user partition set. LU2-only visibility is a promising starting point, but live LUN descriptors, capacity, sector size and GPT geometry must be verified before enabling it. The upstream GPT filter/write guard is not imported.

## First local implementation

The Tank 3 Pro identity-DMA backend is an EDK2 library class whose UFS_DMA_MAPPING_OPS interface matches the v1.13 project mapper. It remains default-disabled and is not an SMMU implementation. DTB identity dma-ranges is used only as a bounds check; runtime translation must be proven separately. Host tests and an AArch64 object compile passed. The library is not yet mapped into the platform DSC or called by MtkUfsDxe.

## Next tasks

1. Map MtkUfsDmaIdentityBackendLib in the platform DSC and connect UfsDmaGetIdentityMappingOps() to the v1.13 mapper without enabling the PCD.
2. Recover exact matching Android 16 vendor kernel source for UFS/PHY/SCPSYS/clock/reset.
3. Determine whether LK leaves UFS PHY/link initialized at DXE entry and whether SiP reset/reference-clock calls are valid on TANK_3.
4. Validate UFS0 MTCMOS/RTFF, clock mux/gates, reset and PMIC sequencing.
5. Prove runtime DMA translation and cache behavior before enabling DMA submission.
6. Adapt ACPI resources and the MT6895 Storport miniport; test read-only enumeration before writes.

No upstream Xiaomi board-specific memory map, panel, touch, PMIC sequence or partition policy is copied.
