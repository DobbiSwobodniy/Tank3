# Android 16 UFS kernel/module evidence — Tank 3 Pro

## Stock image and module provenance

The supplied Android 16 stock archive contains a 64-MiB vendor_boot v4 image. The exact prebuilt package match is recorded in ANDROID16_PREBUILT_MATCH.md.

Its vendor ramdisk contains 214 modules, including ufs-mediatek-mod.ko, ufs-mediatek-dbg.ko, phy-mtk-ufs.ko, clk-mt6895.ko, mtk-scpsys-mt6895.ko, mtk_iommu.ko and mtk_iommu_util.ko. The seven key UFS/PHY/clock/SCPSYS/IOMMU modules are byte-for-byte identical to the OBLUE A16 prebuilt package.

The UFS module vermagic is 6.12.81-android16-6-gca5766f3795d-4k; the boot kernel release is 6.12.81-android16-6-g9d97702e6839-ab15827451-4k. The strings differ despite the exact binary matches. This discrepancy remains unresolved; do not infer module loadability without a live module-load log or exact build configuration.

The exact UFS module imports SMC, reset, clock, regulator, PHY, PM runtime and SCSI-DMA interfaces. Its modules.dep entry has helper/debug/RPMB dependencies but no direct module dependency on mtk_iommu. That does not prove that the UFS bus has no SMMU translation. The DTB UFS node has no iommus or dma-coherent property and inherits the 64-GiB identity dma-ranges aperture from /soc. Runtime DMA mapping and cache coherency remain unproven.

## Android 16 DTB findings

- UFS node: /soc/ufshci@112b0000, compatible mediatek,mt8183-ufshci.
- MMIO: 0x112B0000 + 0x2300.
- No id, phys, iommus or dma-coherent property.
- The public MTK Linux variant driver defaults host_id to 0 when id is absent.
- Flags: mediatek,ufs-rtff-mtcmos, mediatek,ufs-disable-mcq, mediatek,ufs-qos.
- Resets: unipro_rst, crypto_rst, hci_rst.
- Clocks: phy_tx_sym, phy_rx_sym0, phy_rx_sym1, unipro_sys, unipro_sap, phy_sap, ufs_ck, ufs_fde_ck, ufs_fde, ufs.
- Supplies: vcc, vccq, vccq2.
- The DTB has no mediatek,ufs-vcc-by-num property and no VA09 supply property.

The separate phy-mtk-ufs.ko exists, but the UFS node has no phys property. The public 6.12 MTK variant driver permits an unbound M-PHY when PHY lookup returns -ENODEV; therefore the M-PHY and VA09 control path is expected to be skipped on this board.

## Android 16 MT6895 UFS SiP ABI

The exact UFS module's AArch64 disassembly was inspected and cross-checked against the public MediaTek 6.12 SiP header/source from oppo-source/android_kernel_modules_and_devicetree_oppo_mt6993, branch oppo/mt6993_b_16.0.0_find_x9, commit 4d505a4292dab3176a45fec66dc85debc362e24c. That source is an MT6993 platform and is used only to corroborate the shared ABI; board-specific sequences are not copied.

SMC function ID: 0xC2000276. Register layout: x0 FID, x1 command bit, x2 v1, x3 v2, x4 host_id, x5/x6/x7 extra args. Returned a0 is status; GET_VCC_NUM returns selected VCC in a1.

| Command | Bit | Meaning |
|---|---:|---|
| VA09_PWR_CTRL | 0x001 | VA09 regulator secure control |
| DEVICE_RESET | 0x002 | UFS device reset line |
| CRYPTO_CTRL | 0x004 | Inline crypto control |
| REF_CLK_NOTIFICATION | 0x008 | Refclk PRE/POST notification |
| SRAM_PWR_CTRL | 0x020 | UFS SRAM power |
| GET_VCC_NUM | 0x040 | VCC selection in a1 |
| DEVICE_PWR_CTRL | 0x080 | UFS device/VSX low-power control; v2 carries UFS spec version |
| MPHY_CTRL | 0x100 | M-PHY backup/restore |
| MTCMOS_CTRL | 0x200 | RTFF MTCMOS control |
| RPMB_KEY | 0x400 | RPMB secure-key operation, host 0 |

Exact stock-module disassembly confirms:
1. Probe calls DEVICE_PWR_CTRL (0x80, v1=1) after platform initialization.
2. HCE enable calls MPHY_CTRL restore (0x100, v1=1) only if an M-PHY is bound; crypto control (0x04, v1=1) is called when crypto is enabled.
3. Device reset uses DEVICE_RESET (0x02) low then high with delays.
4. Refclk uses REF_CLK_NOTIFICATION (0x08) PRE_CHANGE, writes REFCLK_REQUEST/RELEASE at UFSHCI offset 0x144, waits for ACK, then POST_CHANGE.
5. GET_VCC_NUM (0x40) is conditional on mediatek,ufs-vcc-by-num and returns the selected VCC in a1.
6. SRAM_PWR_CTRL (0x20) is used by UFS suspend/resume hooks.
7. DEVICE_PWR_CTRL (0x80) is used during probe and system/runtime suspend/resume (on at probe/resume, off at suspend).
8. MTCMOS_CTRL (0x200) is used during system/runtime suspend (v1=0) and resume (v1=1) when the RTFF flag is set; it is not called during initial probe/init in the observed module.
9. VA09 power control (0x01) requires a bound M-PHY and VA09 regulator. The Tank 3 Pro DTB has no phys or VA09 supply property, so this path is expected to be skipped.
10. GET_VCC_NUM is conditional on mediatek,ufs-vcc-by-num, absent from the Tank 3 Pro DTB.

These are Linux reference operations, not permission to replay them from UEFI. The exact 6.12.81 source and secure-firmware contract remain unavailable. MtkUfsSipLib models the ABI, but PcdMtkUfsAllowSipCalls=FALSE and no SMC call is issued.

## Local code and safety

MtkUfsSipLib models all command bits and captures return registers; GET_VCC_NUM returns a1. Host tests use a mock ArmCallSmc. The DXE entry point does not execute SMC.

The UFS host-controller PCDs remain zero; PDN/UIC/SMC access remains disabled; the UFS driver still claims no controller and SCSI submission remains unsupported.
