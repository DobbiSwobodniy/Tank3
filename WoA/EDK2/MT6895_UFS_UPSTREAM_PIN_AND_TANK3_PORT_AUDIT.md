# MT6895 UFS DXE upstream pin and Tank3 port audit

## Immutable upstream revision

- Repository: https://github.com/MediaTek-WOA/Mu-MediaTek
- Revision: `1e5dde07dc7a011dc3f4e35e9819f187b165c3d1`
- Driver source: `Silicon/MediaTek/MT6895Pkg/Drivers/MtkUfsDxe/MtkUfsDxe.c`
- INF: `Silicon/MediaTek/MT6895Pkg/Drivers/MtkUfsDxe/MtkUfsDxe.inf`
- Source blob: `21044c41c8c10f515bdbb37c9deb85fbc2b63a2d`
- INF blob: `f7904b9acec1caa360c596dde91a67dfb2d85e4b`

Do not consume the moving `main` branch in a reproducible Tank3 build. Use the immutable revision above and record any later upstream change as a deliberate pin update.

## What this driver actually provides

The upstream DXE driver produces:
- `EDKII_UFS_HOST_CONTROLLER_PROTOCOL` (MMIO access and DMA mapping callbacks)
- `EDKII_UFS_HC_PLATFORM_PROTOCOL` (controller capability override / platform integration)
- a device-path protocol

The generic EDK2 `MdeModulePkg/Bus/Ufs/UfsPassThruDxe` is the consumer. The upstream INF links `ArmSmcLib`, `CacheMaintenanceLib`, `IoLib`, memory allocation and UEFI services, and consumes `gMediaTekTokenSpaceGuid.PcdUfsHostControllerBase`.

## Board assumptions found in upstream source

The source header explicitly assumes the LK bootloader has already initialized the UFS PHY, clocks and UniPro link. It then performs additional MediaTek-specific operations, including:
- XOUFS clock-gating control at UFSHCI offset `0x140`;
- reference-clock request/acknowledge at offset `0x144`;
- secure-monitor UFS device reset using SMC function `0xC2000276`, operation `0x2`;
- HCE and UniPro pre-link/post-link sequences;
- identity DMA mapping, cache maintenance and descriptor allocation below 4 GiB, based on the source's statement that this particular platform has no programmed IOMMU.

These are **upstream board assumptions, not established Tank3 properties**. The upstream comments reference the `pearl` board. Do not copy its reset/clock sequence, SMC calls, identity DMA mapping, cache policy or DMA address width into a Tank3 boot image until each is independently verified against Tank3 Android 16 DTB, LK/ATF behaviour, memory map and SMMU configuration.

## Tank3 facts currently established

- Device: Unihertz Tank 3 Pro / TANK_3, MT6895, Android 16.
- Android 16 DTB-derived UFSHCI candidate resource: base `0x112B0000`, length `0x2300`.
- Existing Windows Storport prototype requires one ACPI memory resource with that base and at least that length.
- The prototype currently has controller handoff disabled and does not touch UFSHCI MMIO or issue DMA. Its ARM64 COFF compile check passed; it is not a linked or signed `.sys`.

The following are not yet confirmed for Tank3 and must remain unresolved:
- UFS0 AO / PDN clock controller base addresses and gate bits;
- UFS power-domain sequencing and clock mux parents;
- UFS reset controller mapping;
- GIC interrupt number and trigger/polarity;
- whether LK leaves UFS PHY/UniPro/link operational through ExitBootServices;
- SMMU stream ID, translation regime, DMA aperture and coherency;
- whether the UFS controller is safe to hand off from DXE to Windows without a reset.

## Required Tank3 integration sequence

1. Parse the actual Android 16 DTB node and its referenced clock, power-domain, reset and interrupt providers. Preserve raw node/property evidence in the repo.
2. Compare the DTB with the exact MT6895 kernel clock/power implementation and the Tank3 LK/ATF source or observable boot state. Do not infer register bases from adjacent address ranges.
3. Establish whether LK already initialized the PHY/link. Prefer a no-reset handoff if proven; never issue the upstream SMC reset experimentally.
4. Establish SMMU/IOMMU translation and DMA reachability before enabling either UEFI or Windows bus mastering.
5. Define an ACPI `_CRS` contract only after memory and interrupt resources are verified. The current `MTKU0001` INF ID is a development placeholder, not a production hardware ID.
6. Bring up UEFI in stages: resource discovery; safe controller capability read; link/device discovery; read-only UFS descriptors; then read-only LUN access. Keep writes disabled.
7. Only after UEFI storage is stable should the Windows Storport miniport be connected to the same controller handoff and a read-only LUN policy.
8. Add GPT and boot-LUN protection before any writable disk exposure. The upstream MediaTek-WOA dual-layer protection design is a separate policy requirement, not a substitute for validating Tank3's physical LUN map.

## Current safety gate

No Tank3-specific DXE UFS driver is enabled yet. No SMC reset, clock gate write, reset-controller write, UFSHCI register access, DMA or storage write is authorized by the current evidence. Keep the existing fail-closed probe and Storport prototypes disabled for hardware access until the evidence above is complete.

## References

- Pinned upstream repository: https://github.com/MediaTek-WOA/Mu-MediaTek/tree/1e5dde07dc7a011dc3f4e35e9819f187b165c3d1
- Pinned DXE source: https://github.com/MediaTek-WOA/Mu-MediaTek/blob/1e5dde07dc7a011dc3f4e35e9819f187b165c3d1/Silicon/MediaTek/MT6895Pkg/Drivers/MtkUfsDxe/MtkUfsDxe.c
- Pinned INF: https://github.com/MediaTek-WOA/Mu-MediaTek/blob/1e5dde07dc7a011dc3f4e35e9819f187b165c3d1/Silicon/MediaTek/MT6895Pkg/Drivers/MtkUfsDxe/MtkUfsDxe.inf
- MediaTek-WOA UFS protection design: https://github.com/MediaTek-WOA/Mu-MediaTek/blob/main/docs/UFS_PROTECTION.md
