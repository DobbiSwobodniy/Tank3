# TANK_3 board bring-up notes

## Target
- Device: Unihertz Tank 3 Pro
- Board/codename: TANK_3
- SoC: MediaTek MT6895 (Dimensity 8200)
- OS target: Windows 11 ARM64
- Source firmware: Android 16 stock

## Hardware data requiring primary-source confirmation

| Item | Current value | Evidence / status |
|---|---:|---|
| UFSHCI MMIO base | 0x112B0000 | Previously extracted from Tank 3 Pro Android 16 DTB; re-verify against exact DTB node |
| UFSHCI MMIO size | 0x2300 | Previously extracted from Tank 3 Pro Android 16 DTB; re-verify |
| UFS IRQ / GSIV | Unknown | Do not assume the reference MT6895 value 169 |
| DRAM banks and reserved ranges | Unknown | Must derive from Tank 3 Pro DTB and stock bootloader/kernel map |
| GICD/GICR base and redistributor stride | Unknown | Must derive from Tank 3 Pro firmware |
| UFS PHY / clocks / resets / regulators | Unknown | Determine whether LK leaves UFS fully initialized and which handoff is safe |
| SMMU/IOMMU stream IDs and DMA aperture | Unknown | Required before choosing identity DMA or an IOMMU mapping |
| UFS LUN geometry and GPT | Unknown | Read from the actual Tank 3 Pro device; never copy yuechu/pearl layout |

## UFS bring-up gates

1. Confirm the UFSHCI node's `reg`, `interrupts`, `clocks`, `resets`, `phys`, `power-domains`, `iommus`, and status properties.
2. Trace the stock LK/kernel handoff and determine which PHY/link/power-mode state survives into UEFI.
3. Audit the reference `MtkUfsDxe` DMA assumptions and descriptor-address width against Tank 3 Pro's SMMU configuration.
4. Expose a diagnostic-only UFS path first; verify controller readiness and link startup without writing storage.
5. Enumerate device descriptors and LUNs read-only; compare capacity and sector size with Android.
6. Only then enable Block I/O and add the Windows Storport miniport ACPI resource description.

## Safety
- No write-protection ranges, LUN selection, GPT offsets or partition assumptions are approved for TANK_3 yet.
- Do not use the reference driver's LUN/GPT write-guard policy until the physical Tank 3 Pro layout is measured.
- Keep stock LK/boot/vendor_boot/vbmeta/dtbo and a proven BROM recovery path.
