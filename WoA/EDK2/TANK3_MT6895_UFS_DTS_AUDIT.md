# Tank3 MT6895 UFS device-tree audit

## Source pin

- Repository: https://github.com/8849-TANK3-Development/android_kernel_oblue_mt6895
- Branch: `lineage-20`
- Commit: `7c10c226b39e45b7fb1d81e9552037caaa999e99`
- Commit message: `ARM64: dts: oblue: Add TANK3 board support`
- DTS file: `arch/arm64/boot/dts/oblue/mediatek/mt6895.dts`
- DTS blob: `236123671782ae2399222d470df010b3f45ad4e0`
- DTBO file: `arch/arm64/boot/dts/oblue/mediatek/tank3.dts`
- DTBO blob: `04e4a299767f4e18fa8e57b6ef0618b4ff66463c`
- Clock bindings: `include/dt-bindings/clock/mt6895-clk.h`
- Power bindings: `include/dt-bindings/power/mt6895-power.h`

The commit message says the DTS and 73-fragment DTBO were restored from a factory TANK3 vendor_boot DTB / DTBO and compared against the binaries (1320 nodes for DTB and 1766 nodes after applying DTBO, with no real property differences). This is valuable board-specific evidence. However, the current user target is Android 16; the exact Android 16 DTB must still be compared byte-/property-wise against this source before declaring every property identical. The older common-device README documents a different DTB container size, so do not conflate those builds.

## UFS controller node found in Tank3 DTS

At `/soc/ufshci@112b0000` (DTS lines 5177–5230):

| Property | Value |
|---|---|
| compatible | `mediatek,mt8183-ufshci` |
| reg | base `0x112B0000`, size `0x2300` |
| interrupts | `GIC_SPI 137 IRQ_TYPE_LEVEL_HIGH` |
| power-domains | `MT6895_POWER_DOMAIN_UFS0_SHUTDOWN` |
| reset-names | `unipro_rst`, `crypto_rst`, `hci_rst` |
| supplies | VEMC, VUFS12, VUFS18 |
| clocks | 6 AO/UniPro/PHY gates, 2 PDN gates, AES UFS mux, UFS mux |

### Interrupt translation

The DT entry is GIC SPI 137, level-high. The GIC interrupt ID / ACPI GSIV is SPI number + 32 = **169**. This confirms the previously considered 169 candidate against the Tank3 DTS source. ACPI polarity/trigger must remain level/high; the final ACPI interrupt descriptor still needs checking against the target firmware's GIC ACPI tables and interrupt-controller setup.

## Clock controller provider blocks

The same DTS defines:
- `ufs_ao_config_clk`: syscon base `0x112B8000`, size `0x1000`, compatible `mediatek,mt6895-ufs_ao_config`.
- `ufs_pdn_cfg_clk`: syscon base `0x112BC000`, size `0x1000`, compatible `mediatek,mt6895-ufs_pdn_cfg`.

The UFS node's clock order and binding IDs are:

| Index | Clock name | Binding ID |
|---:|---|---:|
| 0 | phy_tx_sym | AO 0 |
| 1 | phy_rx_sym0 | AO 1 |
| 2 | phy_rx_sym1 | AO 2 |
| 3 | unipro_sys | AO 3 |
| 4 | unipro_sap | AO 4 |
| 5 | phy_sap | AO 5 |
| 6 | ufs_ck | PDN 0 |
| 7 | ufs_fde_ck | PDN 1 |
| 8 | ufs_fde | TOP AES UFSFDE selector |
| 9 | ufs | TOP U selector |

The first six IDs are defined in `include/dt-bindings/clock/mt6895-clk.h` as 0–5; PDN IDs are 0 and 1. This establishes names/IDs and provider MMIO windows, not the complete clock parent rates or a safe sequence to toggle them. Do not write to these providers yet.

## Reset-controller metadata

The AO provider's nested reset controller defines UniPro reset at offset `0x44`, bit 1, with clear offset `0x48`.

The PDN provider's nested reset controller defines:
- UFS crypto reset: offset `0x44`, bit 0, clear offset `0x48`;
- UFSHCI reset: offset `0x44`, bit 1, clear offset `0x48`.

These are DTS reset-provider descriptions, not permission to pulse resets. Confirm active level, provider implementation semantics and bootloader handoff before any write.

## Power domain

The power binding is:
- `MT6895_POWER_DOMAIN_UFS0_SHUTDOWN = 2`.

The pinned LineageOS/source DTS references this domain, but the exact Android 16 binary DTB node does **not** contain a standard `power-domains` property; it instead sets `mediatek,ufs-rtff-mtcmos`. See `TANK3_ANDROID16_UFS_BINARY_DTB_AUDIT.md`. Do not reuse the source DTS power-domain property as the Android 16 ACPI contract. The RTFF MTCMOS secure-firmware behavior must be understood before any UFSHCI MMIO access.

## DMA / IOMMU finding

The UFS controller node itself has no `iommus` or `dma-ranges` property in this DTS block. That is **not** enough to declare identity DMA safe: the actual SMMU/IOVA configuration, stream IDs, firmware stage-1/stage-2 mappings, memory attributes and DMA aperture still need inspection. Keep UEFI and Storport bus mastering disabled until this is proven.

## Immediate implementation decision

- Correct the candidate ACPI interrupt from “unverified GSIV 169” to “DTS-backed candidate GSIV 169, level-high”, pending ACPI/GIC table cross-check.
- Keep the existing UEFI probe and Windows Storport code fail-closed.
- Next work: resolve clock provider register semantics and the UFS0 shutdown domain using this exact kernel source, then compare this DTS with the exact Android 16 DTB extracted from the stock vendor_boot.
- Do not use the generic `mt8183-ufshci` compatible as evidence that MT8183 clock/reset handling is valid on MT6895.

## Source URLs

- Pinned kernel tree: https://github.com/8849-TANK3-Development/android_kernel_oblue_mt6895/tree/7c10c226b39e45b7fb1d81e9552037caaa999e99
- Tank3 DTS: https://github.com/8849-TANK3-Development/android_kernel_oblue_mt6895/blob/7c10c226b39e45b7fb1d81e9552037caaa999e99/arch/arm64/boot/dts/oblue/mediatek/mt6895.dts
- Tank3 DTBO: https://github.com/8849-TANK3-Development/android_kernel_oblue_mt6895/blob/7c10c226b39e45b7fb1d81e9552037caaa999e99/arch/arm64/boot/dts/oblue/mediatek/tank3.dts
- Clock binding header: https://github.com/8849-TANK3-Development/android_kernel_oblue_mt6895/blob/7c10c226b39e45b7fb1d81e9552037caaa999e99/include/dt-bindings/clock/mt6895-clk.h
- Power binding header: https://github.com/8849-TANK3-Development/android_kernel_oblue_mt6895/blob/7c10c226b39e45b7fb1d81e9552037caaa999e99/include/dt-bindings/power/mt6895-power.h


## Exact Android 16 binary cross-check

The Library copy of the Android 16 `vendor_boot.img` was extracted and parsed. Its UFS node matches the controller base/size, GIC SPI 137, clock phandles/indices and reset phandles/names recorded above, but differs on power-domain representation and adds `mediatek,ufs-disable-mcq`. The exact binary evidence is in `WoA/EDK2/TANK3_ANDROID16_UFS_BINARY_DTB_AUDIT.md`.
