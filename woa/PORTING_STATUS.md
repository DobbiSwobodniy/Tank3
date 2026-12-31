# Tank 3 Pro — Windows on ARM64 port

Target: **Unihertz Tank 3 Pro / TANK_3 / MediaTek MT6895 (Dimensity 8200)**.
Target OS: **Windows 11 ARM64**, booting from internal UFS. Android 16 stock firmware is the hardware-description and boot-chain reference.

## Upstream sources pinned as Git submodules

- `vendor/Mu-MediaTek` — MediaTek Project Mu / EDK2 UEFI ports. Initial pin: `1e5dde07dc7a011dc3f4e35e9819f187b165c3d1`.
- `vendor/MediaTek-WOA-Drivers` — Windows ARM64 drivers. Initial pin: `63eda3ae12957cd1ef4f3242bb6bd9ee18ff3682`.

The submodules preserve upstream history and licenses. Device-specific code for TANK_3 belongs in this repository; do not modify upstream Xiaomi device packages as a shortcut.

## Porting strategy

1. Reuse the shared MT6895 SoC package and audit the UFS DXE + pass-through stack.
2. Use yuechu (MT6895 / Dimensity 8200) as the closest working reference, and pearl as a second board comparison.
3. Create a separate TANK_3 platform package only after the Tank 3 Pro DRAM map, GIC topology, clocks/resets, UFS PHY/UniPro state and ACPI resources are verified from its own Android 16 firmware.
4. Adapt the Windows UFS miniport only after matching the Tank 3 Pro UFS controller, interrupt, DMA/IOMMU and LUN layout.
5. Build and validate in stages; do not flash an experimental UEFI image until serial/log recovery and a tested stock restore path exist.

## Known board facts and cautions

- SoC: MT6895 / Dimensity 8200.
- UFSHCI base recorded from Tank 3 Pro Android 16 DTB analysis: `0x112B0000`.
- UFSHCI register window recorded from the same analysis: `0x2300`.
- These values still need to be cross-checked against the exact stock DTB and reserved-memory/IOMMU data before use in a platform build.
- Do **not** copy yuechu/pearl memory maps, GIC bases, CPU MPIDRs, GSIVs, PMIC sequences, panel or touch configuration. Those are board-specific.
- The upstream MT6895 Windows miniport currently identifies `ACPI\\MTKU0001` and documents GSIV 169 for its reference board. GSIV 169 is **not confirmed for TANK_3**.

## Current stage

Repository integration and upstream source audit. No TANK_3 UEFI image or Windows driver has been built or hardware-tested yet.
