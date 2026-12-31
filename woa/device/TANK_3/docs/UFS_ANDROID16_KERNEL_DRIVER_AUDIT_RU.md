# Android 16 UFS kernel/module evidence — Tank 3 Pro

## Stock image and module provenance

The supplied Android 16 stock archive contains a 64-MiB vendor_boot v4 image. SHA-256: `06c996cdb12d48f109d293489b7398cea441af35a2f191203c8d41a79a295f1c`.

Its PLATFORM ramdisk contains 214 modules, including `ufs-mediatek-mod.ko`, `ufs-mediatek-dbg.ko`, `phy-mtk-ufs.ko`, `clk-mt6895.ko`, `mtk-scpsys-mt6895.ko`, `mtk_iommu.ko` and `mtk_iommu_util.ko`.

The UFS module vermagic is `6.12.81-android16-6-gca5766f3795d-4k`; the boot kernel release is `6.12.81-android16-6-g9d97702e6839-ab15827451-4k`. The build IDs differ. These modules are evidence/reference only and must not be transplanted or loaded as a matching set.

The UFS module imports SMC, reset, clock, regulator, PHY and SCSI-DMA interfaces. It has no direct module dependency on `mtk_iommu.ko`; that does not prove that the UFS bus has no SMMU translation. The DTB UFS node has no `iommus` or `dma-coherent` property and inherits the 64-GiB identity `dma-ranges` aperture from `/soc`. Runtime DMA mapping and cache coherency remain unproven.

## Android 16 DTB findings

- UFS node: `/soc/ufshci@112b0000`, compatible `mediatek,mt8183-ufshci`.
- MMIO: `0x112B0000 + 0x2300`.
- No `id`, `phys`, `iommus` or `dma-coherent` property.
- The public MTK Linux variant driver defaults host_id to 0 when `id` is absent.
- Flags: `mediatek,ufs-rtff-mtcmos`, `mediatek,ufs-disable-mcq`, `mediatek,ufs-qos`.
- Resets: `unipro_rst`, `crypto_rst`, `hci_rst`.
- Clock names: `phy_tx_sym`, `phy_rx_sym0`, `phy_rx_sym1`, `unipro_sys`, `unipro_sap`, `phy_sap`, `ufs_ck`, `ufs_fde_ck`, `ufs_fde`, `ufs`.
- Supplies: `vcc`, `vccq`, `vccq2`.

The separate `phy-mtk-ufs.ko` exists in the module set, but the UFS node has no `phys` property. The public 6.12 MTK variant driver permits an unbound M-PHY when PHY lookup returns `-ENODEV`; do not assume this PHY module is attached to the controller.

## 6.12 MediaTek UFS SiP reference ABI

Public reference source:
- Repository: `oppo-source/android_kernel_modules_and_devicetree_oppo_mt6993`
- Branch: `oppo/mt6993_b_16.0.0_find_x9`
- Commit: `4d505a4292dab3176a45fec66dc85debc362e24c`
- Files: `kernel/kernel_device_modules-6.12/drivers/ufs/ufs-mediatek.c` and `ufs-mediatek-sip.h`.

This is an MT6993 platform and is used only as a cross-check for the shared MediaTek 6.12 UFS SiP ABI. The Tank 3 Pro vendor_boot binary has compatible symbol/string evidence, but byte-identical source correspondence is not proven.

The SMC function ID is `MTK_SIP_SMC_CMD(0x276)`, resolving to `0xC2000276` for AArch64 SMC64/SIP-owner calls. Register arguments:
- x0: function ID
- x1: command bit
- x2: v1
- x3: v2
- x4: host_id
- x5/x6/x7: v3/v4/v5

Command bits:
- bit 1: device reset
- bit 2: crypto control
- bit 3: reference-clock notification
- bit 8: M-PHY backup/restore
- bit 9: RTFF MTCMOS control

The Linux variant source reads host `id` from DT and defaults to 0. If `mediatek,ufs-rtff-mtcmos` is present, init requests MTCMOS OFF/restore then ON. Its refclk path sends SMC PRE_CHANGE, writes REFCLK_REQUEST/RELEASE at UFSHCI register 0x144, waits for ACK, then sends POST_CHANGE. During HCE enable it asserts HCI, crypto and UniPro resets, waits 100–110 microseconds, deasserts UniPro, crypto and HCI, and sets XOUFS_CTRL bit 7 at 0x140.

These are Linux reference operations, not permission to replay them from UEFI. The exact 6.12.81 Tank 3 Pro kernel source and secure-firmware contract remain unavailable; SMC, reset and clock writes stay disabled.

## Local code

`MtkUfsSipLib` models the SMC argument layout and exposes MTCMOS, refclk, device-reset, crypto and M-PHY helpers. It is guarded by `PcdMtkUfsAllowSipCalls=FALSE`. The DXE entry point only builds/checks an argument block; it does not execute SMC. Host tests use a mock `ArmCallSmc` to validate arguments and the disabled-by-default gate.

The UFS host-controller PCDs remain zero; PDN/UIC/SMC access remains disabled; the UFS driver still claims no controller and SCSI submission remains unsupported.
