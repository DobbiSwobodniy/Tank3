# Tank 3 Pro UFS / MediaTek-WOA source audit

## User source baseline

Recovered `Tank3ProWoA_source_v1.13.zip`, SHA-256 `c4a934cdaabce1c9fa3b7eb2c6b25f9b380b23c00f7c2636de352b03645c40e1`. Its complete static audit/host-test/AArch64 compile script passed locally.

## MediaTek-WOA upstream

- Mu-MediaTek: 1e5dde07dc7a011dc3f4e35e9819f187b165c3d1
- MediaTek-WOA-Drivers: 63eda3ae12957cd1ef4f3242bb6bd9ee18ff3682

The MT6895 UEFI reference includes MtkUfsDxe, MtkUfsPassThruDxe and MtkUfsDiagDxe. It assumes bootloader-initialized PHY/clocks/UniPro and uses board-specific SiP and identity-DMA assumptions. Do not copy its board sequence into Tank 3 Pro without matching firmware evidence.

## OBLUE Android 16 prebuilt kernel package

Repository: oblue-mediatek-dev/android_device_oblue_TANK3-kernels, branch uwu-17.0, commit d13937b12012dd71c33a986c16116e8f6951445a. The package is pinned at vendor/OBLUE-TANK3-A16-Kernel-Prebuilt. Its kernel-headers/Makefile reports Linux 6.12.81.

This is a prebuilt package, not the matching kernel source. The repository has no full kernel source, .config, Module.symvers, vmlinux or kernel build scripts. Use it as an exact binary reference only.

Git blob SHA-1 comparisons confirm that the user's boot.img-kernel equals OBLUE Image.gz; the DTB extracted from vendor_boot.img equals dtbs/mt6895.dtb; dtbo.img, modules.load and modules.load.recovery also match. Seven key modules match byte-for-byte: clk-mt6895.ko, mtk-scpsys-mt6895.ko, mtk_iommu.ko, mtk_iommu_util.ko, phy-mtk-ufs.ko, ufs-mediatek-dbg.ko and ufs-mediatek-mod.ko. Exact hashes are recorded in woa/device/TANK_3/docs/ANDROID16_PREBUILT_MATCH.md.

The older OBLUE Tank 3 source branches remain Linux 5.10.x and corroborate UFSHCI 0x112B0000 + 0x2300, SPI 137 / GSIV 169, ten clock dependencies, UFS0_SHUTDOWN, VEMC/VUFS12/VUFS18 supplies and unipro_rst/crypto_rst/hci_rst. They are hardware references, not the installed 6.12.81 source.

## Android 16 stock vendor_boot module audit

The supplied stock vendor_boot contains 214 modules, including ufs-mediatek-mod.ko, ufs-mediatek-dbg.ko, phy-mtk-ufs.ko, clk-mt6895.ko, mtk-scpsys-mt6895.ko and mtk_iommu.ko. The UFS module imports secure-monitor, reset, clock, regulator, PHY and SCSI-DMA interfaces.

The UFS module vermagic is 6.12.81-android16-6-gca5766f3795d-4k; the boot kernel release is 6.12.81-android16-6-g9d97702e6839-ab15827451-4k. These strings differ even though the kernel image and selected module binaries are exact matches to the OBLUE prebuilt package. This discrepancy remains unresolved; do not infer module loadability without a live module-load log or exact build configuration.

The Android 16 DTB UFS node:
- /soc/ufshci@112b0000, compatible mediatek,mt8183-ufshci.
- MMIO 0x112B0000 + 0x2300; SPI 137 / expected GSIV 169.
- No id, phys, iommus or dma-coherent property.
- host_id therefore defaults to 0 in the public MTK Linux variant driver.
- Flags: mediatek,ufs-rtff-mtcmos, mediatek,ufs-disable-mcq, mediatek,ufs-qos.
- Resets: unipro_rst, crypto_rst, hci_rst.
- Clocks: phy_tx_sym, phy_rx_sym0, phy_rx_sym1, unipro_sys, unipro_sap, phy_sap, ufs_ck, ufs_fde_ck, ufs_fde, ufs.
- Supplies: vcc, vccq, vccq2.
- /soc/dma-ranges is identity over 64 GiB. This is not proof of runtime DMA reachability or cache coherency.

The separate phy-mtk-ufs module exists, but the UFS node has no phys property. The public 6.12 MTK driver permits an unbound M-PHY when lookup returns -ENODEV; do not assume this PHY driver is attached.

## 6.12 MediaTek UFS SiP reference ABI

Reference source: oppo-source/android_kernel_modules_and_devicetree_oppo_mt6993, branch oppo/mt6993_b_16.0.0_find_x9, commit 4d505a4292dab3176a45fec66dc85debc362e24c. This is an MT6993 platform and is used only to cross-check the shared MediaTek 6.12 UFS ABI; byte-identical correspondence with the Tank 3 module is unproven.

The source header defines MTK_SIP_UFS_CONTROL = MTK_SIP_SMC_CMD(0x276), AArch64 SMC64 function ID 0xC2000276. Arguments: x0 FID, x1 command, x2 v1, x3 v2, x4 host_id, x5/x6/x7 v3/v4/v5; a0 is status and GET_VCC_NUM returns the selection in a1.

Full command bits: bit 0 VA09 power, bit 1 device reset, bit 2 crypto, bit 3 refclk notification, bit 5 SRAM power, bit 6 get VCC number, bit 7 device power, bit 8 M-PHY backup/restore, bit 9 RTFF MTCMOS, bit 10 RPMB key.

The exact stock UFS module disassembly shows: probe calls DEVICE_PWR_CTRL 0x80 with v1=1; HCE enable calls M-PHY restore 0x100 only if M-PHY is bound and crypto enable 0x04 when crypto is enabled; device reset uses 0x02 low then high; refclk uses 0x08 PRE_CHANGE/POST_CHANGE around REFCLK_REQUEST/RELEASE at 0x144; GET_VCC_NUM 0x40 is conditional on mediatek,ufs-vcc-by-num; SRAM power 0x20 is used by UFS suspend/resume hooks; and MTCMOS 0x200 is used by system/runtime suspend (v1=0) and resume (v1=1) when the RTFF property is set. The observed module does not issue MTCMOS during initial probe/init. Tank 3 Pro has no phys property and the driver tolerates an unbound M-PHY, so M-PHY/VA09 paths are expected to be skipped. The vcc-by-num property is absent, so GET_VCC_NUM is expected to be skipped. Full mapping and conditions are documented in woa/device/TANK_3/docs/UFS_SIP_ABI_ANDROID16_RU.md. All calls remain disabled in UEFI.

## Windows Storport miniport reference

The pinned `MediaTek-WOA-Drivers/soc/mt6895/mtkufs` miniport matches ACPI HID `MTKU0001`. Its `MtkUfsInitialize()` requires HCE=1 and HCS.DevicePresent=1, so it assumes UEFI already initialized the PHY/power/UniPro link. It does not perform Tank 3 Pro RTFF MTCMOS or PMIC sequencing.

The driver uses the first ACPI access range if present; otherwise it falls back to 0x112B0000/0x3000. Tank 3 Pro DTB describes 0x112B0000/0x2300, so ACPI must supply the exact range and GSIV 169. The driver allocates a fixed 32-entry ring, uses StorPortGetPhysicalAddress for DMA, advertises 32/64-bit DMA, and does not visibly gate 64-bit addresses on CAP.64AS. It also stops rings with a fixed delay rather than polling readiness.

The reference exposes physical LU2 as OS LUN0 and includes a virtual GPT overlay/write guard with a 4096-byte sector assumption. It maps SGL physical addresses using MmMapIoSpace; this must be reviewed against actual Storport DMA/IOMMU semantics. See `woa/device/TANK_3/windows/MTKUFS_MINIPORT_AUDIT_RU.md`. The ACPI ASL template is reference-only and not yet compiled or integrated.

## Local EDK2 implementation

- MtkUfsDma.c builds UCD/UTRD/PRDT and cache synchronization.
- MtkUfsDmaAlloc.c allocates pages below the DTB aperture but leaves DeviceAddressValid FALSE.
- MtkUfsDmaMap.c requires explicit platform Map/Unmap callbacks; no MT6895 mapper exists.\n- MtkUfsQuery.c builds standard READ_DESC Query UPIUs and validates responses; MtkUfsDesc.c parses Device/Unit/Geometry descriptors. Neither is yet connected to live UTRL submission.
- UfsConfigureUtrl requires Mapped and DeviceAddressValid, and writes DeviceAddress, not EFI physical Base.
- MtkUfsDxeEntryPoint remains inert; UfsExecScsi returns EFI_UNSUPPORTED.
- MtkUfsSipLib builds the SMC register argument block and has PCD-gated wrappers. PcdMtkUfsAllowSipCalls is FALSE; the DXE entry only validates argument layout and never executes SMC.
- UFSHCI MMIO PCDs are zero; AO writes, PDN reads, UIC and SMC are disabled.

## Next steps

1. Recover exact matching Android 16 6.12.81 vendor-kernel source and secure-firmware behavior.
2. Prove UFS0 RTFF MTCMOS, clock mux/gates, reset and PMIC sequencing.
3. Prove runtime DMA/SMMU mapping and cache coherency before implementing Map/Unmap.
4. Build the full EDK2 platform and run only PCD-gated read-only probes.
5. Adapt the Windows Storport miniport to ACPI resources, DMA semantics, UFS capability registers and live LU descriptors.
6. Implement read-only UFS device descriptor/Query and SCSI path only after the hardware and DMA prerequisites are met.
