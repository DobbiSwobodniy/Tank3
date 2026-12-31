# Tank 3 Pro UFS / MediaTek-WOA source audit

## User source baseline

The recovered `Tank3ProWoA_source_v1.13.zip` SHA-256 is `c4a934cdaabce1c9fa3b7eb2c6b25f9b380b23c00f7c2636de352b03645c40e1`. Its complete static audit/host-test/AArch64 compile script passed locally.

## MediaTek-WOA upstream

- Mu-MediaTek: 1e5dde07dc7a011dc3f4e35e9819f187b165c3d1
- MediaTek-WOA-Drivers: 63eda3ae12957cd1ef4f3242bb6bd9ee18ff3682

The MT6895 UEFI reference includes MtkUfsDxe, MtkUfsPassThruDxe and MtkUfsDiagDxe. The reference driver assumes the bootloader has already initialized PHY, clocks and UniPro; it uses MediaTek SiP reset/reference-clock calls and identity-DMA assumptions. Do not copy its board-specific sequence or identity-DMA behavior into Tank 3 Pro without matching firmware evidence.

## OBLUE Tank 3 family source

- Kernel repo: 8849-TANK3-Development/android_kernel_oblue_mt6895
- lineage-20 commit: 7c10c226b39e45b7fb1d81e9552037caaa999e99 (Linux 5.10.198)
- Common device tree commit: 13d7d1a3229e9bfb47fe7814b7254b2eca91233a
- Tank 3 product config commit: 0313d5ce19e4bf2ba71e00aac2827928547bbd71

The public Tank 3 family DTS corroborates UFSHCI 0x112B0000 + 0x2300, SPI 137 / GSIV 169, ten clock dependencies, UFS0_SHUTDOWN, VEMC/VUFS12/VUFS18 supplies and unipro_rst/crypto_rst/hci_rst. Newer public branches were checked; the kernel sources remain 5.10.x, not the current 6.12.81 Android 16 build. This is a hardware-family reference only.

## Android 16 DTB audit

- UFS node: /soc/ufshci@112b0000, compatible mediatek,mt8183-ufshci.
- AO syscon: 0x112B8000; PDN syscon: 0x112BC000.
- Clock names: phy_tx_sym, phy_rx_sym0, phy_rx_sym1, unipro_sys, unipro_sap, phy_sap, ufs_ck, ufs_fde_ck, ufs_fde, ufs.
- Resets: unipro_rst, crypto_rst, hci_rst.
- Supplies: vemc, mt6363_vufs12, mt6363_vufs18. DTB regulator constraints are not runtime voltage setpoints.
- Flags: mediatek,ufs-rtff-mtcmos, mediatek,ufs-disable-mcq, mediatek,ufs-qos.
- /soc/dma-ranges identity aperture [0,64 GiB), no UFS iommus or dma-coherent property. This does not prove runtime DMA translation or cache coherency.

## Local driver architecture from v1.13

- MtkUfsDma.c builds UCD/UTRD/PRDT and performs cache synchronization.
- MtkUfsDmaAlloc.c allocates pages below the 64-GiB aperture but deliberately leaves DeviceAddressValid FALSE.
- MtkUfsDmaMap.c requires explicit platform Map/Unmap callbacks. There is no MT6895 mapper.
- MtkUfsDxeEntryPoint returns EFI_UNSUPPORTED and claims no controller.
- UfsExecScsi returns EFI_UNSUPPORTED; no doorbell or SCSI request is issued.
- Probe PCDs default to zero; PDN and UIC access are gated; AO clock writes are disabled.

The prior experimental identity mapper was removed because converting an EFI physical/CPU pointer directly to a device address is not proof of DMA reachability and contradicts the v1.13 design contract.

## Fix applied

UfsConfigureUtrl previously programmed UTRLBA/UTRLBAU from Utrl.Base. It now requires Utrl.Mapped and Utrl.DeviceAddressValid, checks DeviceAddress alignment/address width, and writes Utrl.DeviceAddress. This prevents a future queue start from silently using an unverified EFI physical address.

## Next steps

1. Recover matching 6.12.81 vendor kernel source, LK/secure-firmware behavior, and exact platform resource sequence.
2. Establish UFS0 power-domain/RTFF, clocks, resets, PHY and PMIC order.
3. Prove DMA/IOMMU/SMMU mapping and cache coherency before implementing Map/Unmap.
4. Build a full EDK2 platform and run only the PCD-gated read-only probes.
5. Add UFS device descriptor/Query and SCSI read-only path only after the hardware and DMA prerequisites are satisfied.
