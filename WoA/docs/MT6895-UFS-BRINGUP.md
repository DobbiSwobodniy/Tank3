# Tank3ProWoA — MT6895 UFS bring-up checkpoint

Date: 2027-01-01

## Known-good build checkpoint

- Repository: `DobbiSwobodniy/Tank3`
- Branch: `Tank3ProWoA`
- Commit: `7bdbf3caf17ea74d6711a1553d64e35ccf50145d`
- GitHub Actions run: [#19](https://github.com/DobbiSwobodniy/Tank3/actions/runs/53042327874)
- Run ID: `53042327874`
- Job `build-aarch64`: success
- Artifact: `Tank3ProWoA-UFS-Probe-AARCH64`
- Artifact ID: `18362050732`
- ZIP SHA-256: `08353b06cc454a014e6a433ff90385943af2d20b750fc27120aabe03aed881a0`
- Extracted EFI image: `MtkUfsProbeDxe.efi`, 16,384 bytes
- EFI SHA-256: `c47707c76c0f293a5c031785631cbe72a758bd17a79342addccf1df53a91243c`
- Verified PE/COFF: PE32+, ARM64 machine `0xaa64`, EFI boot-service driver.

The ZIP artifact was also copied to the user's persistent ChatGPT Library:
`/Projects/Tank3ProWoA/checkpoints/Run-19-MtkUfsProbeDxe-AARCH64.zip`.

## What this build proves — and does not prove

It proves that the EDK2 AARCH64 build pipeline links the current GCD-only UFS probe into a valid ARM64 EFI DXE image. The probe checks the GCD descriptor for the candidate UFSHCI range and deliberately does not read or write UFS MMIO, clocks, reset, or DMA.

It is **not** a UFS host-controller driver, does not enumerate the UFS device, is not a Windows storage driver, and has not been tested on the phone. Do not install it as a production driver or enable ACPI enumeration based on this checkpoint.

## Tank 3 Android 16 platform facts currently extracted

- UFSHCI candidate MMIO: `0x112B0000`, length `0x2300`.
- DT interrupt cells: `[0, 137, 4, 0]`; GSIV 169 is a candidate translation and still needs cross-check against the target firmware's ACPI/GIC routing.
- Android DTB marks `mediatek,ufs-rtff-mtcmos` and `mediatek,ufs-disable-mcq`.
- No standard `power-domains`, `iommus`, `dma-coherent`, or explicit UFS PHY phandle is currently exposed on the UFS node.
- The initial Windows path must therefore target legacy UTP transfer lists, not MCQ.
- ACPI UFS device remains disabled (`_STA = 0`) until resource, interrupt, power/clock ownership, and DMA translation are validated.

## Upstream MT6895 reference audit

Reference source: `MediaTek-WOA/Mu-MediaTek`, file
`Silicon/MediaTek/MT6895Pkg/Drivers/MtkUfsDxe/MtkUfsDxe.c`,
blob `21044c41c8c10f515bdbb37c9deb85fbc2b63a2d` (retrieved 2027-01-01).

Its INF blob is `f7904b9acec1caa360c596dde91a67dfb2d85e4b`.

The upstream driver explicitly targets MT6895 **pearl**, and its source assumes LK has already initialized the PHY, clocks, and UniPro link. It then performs vendor-specific XOUFS clock-gating writes, a reference-clock request, an MTK SiP SMC device-reset request (`0xC2000276`, operation `0x2`), HCE sequencing, UIC/UniPro commands, and identity DMA mapping on a platform assumed not to have an active IOMMU.

Those are reference behaviors only, **not validated Tank 3 Pro behavior**. Do not copy the SMC reset, clock writes, HCE sequence, identity DMA, or ACPI interrupt into the Tank 3 build until each platform assumption is proven from Tank 3's LK/ATF/kernel sources and firmware tables.

## Next engineering gates

1. Trace Tank 3's actual LK/ATF UFS initialization and handoff: PHY, UFS0 MTCMOS, AO/PDN/TOPCKGEN clocks, reference clock, reset ownership, and whether UniPro remains linked at ExitBootServices.
2. Establish the exact UFS DMA/IOMMU/SMMU translation and cache-coherency contract. Do not assume identity DMA.
3. Validate the interrupt against Tank 3 firmware ACPI/GIC tables; GSIV 169 remains provisional.
4. Only then add a Tank3-specific UEFI platform provider and generic UFS PassThru integration, initially read-only and with ACPI still disabled until end-to-end enumeration works.
5. Build and archive every successful intermediate EFI image independently, so later packaging or ACPI changes do not discard a known-good binary.

## Fail-closed policy

Until the gates above are met: no raw UFS MMIO, no SMC reset, no clock/reset writes, no DMA ring allocation or doorbell, no storage writes, no ACPI enablement, and no claim that Windows can boot from the internal UFS.
