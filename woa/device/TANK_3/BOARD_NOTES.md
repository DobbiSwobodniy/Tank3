# TANK_3 board bring-up notes

Target: Unihertz Tank 3 Pro / TANK_3 / MT6895 / Android 16 / Windows 11 ARM64.

## UFSHCI — exact Tank 3 Pro DTB

- Node: /soc/ufshci@112b0000
- Compatible: mediatek,mt8183-ufshci
- MMIO: base 0x112B0000, size 0x2300
- GICv3 interrupt tuple: <0 0x89 0x4 0>; SPI INTID 137, translated GSIV 169. ACPI MADT routing and live delivery still require testing.
- AO syscon: 0x112B8000; PDN syscon: 0x112BC000; TOPCKGEN: 0x10000000.

Ten clocks: phy_tx_sym, phy_rx_sym0, phy_rx_sym1, unipro_sys, unipro_sap, phy_sap, ufs_ck, ufs_fde_ck, ufs_fde, ufs.

Three resets: unipro_rst, crypto_rst, hci_rst.

Three supplies: vemc, mt6363_vufs12, mt6363_vufs18. DTB constraints do not establish runtime voltage values or enable order.

Clock topology audit: six AO gates, two PDN gates, TOPCKGEN mux IDs 49/50. PDN access is unsafe unless UFS0 power-domain state is known ON. UFS0 MTCMOS/RTFF sequencing, regulator control, reset order and PHY tuning are not implemented.

## DMA / IOMMU

- UFS node has no explicit iommus or iommu-map property.
- Inherited /soc/dma-ranges describes identity translation over [0, 64 GiB).
- UFS node has no dma-coherent property; treat DMA as non-coherent and require direction-specific cache maintenance.
- These are DT facts, not runtime proof that SMMU/security firmware leaves the controller in identity-DMA mode.
- UTRL/UTMRL submission and doorbell remain disabled until controller-visible DMA addresses and cache coherency are proven.

## UFS logical units

Android 16 scatter maps LU0 to preloader, LU1 to preloader_backup, and LU2 to the user/Android partition set (73 entries in the extracted mapping). This is a static scatter-derived map. Verify live UFS descriptors, LUN capacity, block size and GPT on-device before exposing storage to Windows.

## Bring-up gates

1. Recover matching vendor-kernel UFS, clock, reset, PHY and SCPSYS source; DTB phandles alone are insufficient to derive sequencing.
2. Prove UFS0 MTCMOS/RTFF ownership and PMIC regulator order before PDN/PHY writes.
3. Verify GIC-to-ACPI routing and runtime controller state.
4. Prove DMA translation/security state and non-coherent cache contract before enabling DMA.
5. Enumerate UFS read-only and compare all LUNs/capacities with Android before Block I/O.

Safety: keep UFSHCI PCDs zero until power/clock/reset/handoff is verified. Do not copy Xiaomi memory maps, CPU MPIDRs, panel, touch, PMIC sequences or partition policy. Do not flash an experimental UEFI image.
