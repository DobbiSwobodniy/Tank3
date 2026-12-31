# Tank 3 Pro — Windows 11 ARM64 port status

Target: Unihertz Tank 3 Pro / TANK_3 / MT6895 (Dimensity 8200), Windows 11 ARM64 from internal UFS. The installed Android 16 DTB and firmware are the primary hardware evidence.

## Source baseline recovered

The exact user Library archive `Tank3ProWoA_source_v1.13.zip` was found and materialized. SHA-256 verified: `c4a934cdaabce1c9fa3b7eb2c6b25f9b380b23c00f7c2636de352b03645c40e1`.

The EDK2 Tank3ProPkg sources, UFS DMA/descriptor implementation, AO/PDN/topology/UIC diagnostics and host tests are now being maintained in this repository. The archive's source claims and test scripts were checked directly; `tools/run_all_checks.sh` from the archive passed all static audits, host tests and AArch64 object compiles in the local working environment.

## Repository integration

- Branch: tank3pro-woa-port.
- vendor/Mu-MediaTek: pinned to 1e5dde07dc7a011dc3f4e35e9819f187b165c3d1.
- vendor/MediaTek-WOA-Drivers: pinned to 63eda3ae12957cd1ef4f3242bb6bd9ee18ff3682.
- vendor/OBLUE-MT6895-Common: pinned to 13d7d1a3229e9bfb47fe7814b7254b2eca91233a.
- vendor/OBLUE-TANK3-Device: pinned to 0313d5ce19e4bf2ba71e00aac2827928547bbd71.
- OBLUE Tank 3 family kernel reference: android_kernel_oblue_mt6895, branch lineage-20, commit 7c10c226b39e45b7fb1d81e9552037caaa999e99 (Linux 5.10.198). Newer public branches checked (lineage-21/22.1/22.2 and rice/lineage-23.0) remain 5.10; none is the matching 6.12.81 source.

## Verified static hardware data

- UFSHCI /soc/ufshci@112b0000, compatible mediatek,mt8183-ufshci, MMIO 0x112B0000 + 0x2300.
- GIC SPI INTID 137 / expected GSIV 169; ACPI routing and live interrupt delivery are untested.
- AO syscon 0x112B8000; PDN syscon 0x112BC000.
- Ten clock references, three reset references and three PMIC supply phandles.
- UFS flags include mediatek,ufs-rtff-mtcmos, mediatek,ufs-disable-mcq and mediatek,ufs-qos.
- /soc/dma-ranges describes identity translation over 64 GiB, but this is DT evidence only. UFS has no explicit iommus or dma-coherent property. Runtime SMMU/bus translation and cache behavior remain unproven.
- Android 16 scatter maps LU0 to preloader, LU1 to preloader_backup, and LU2 to the user/Android partition set. Live LUN descriptors and capacity still need verification.

## Current EDK2 implementation

1. UFS descriptor builder: UCD command/response/PRDT layout, UTRD DW6/DW7 encoding, UPIU direction and aperture checks.
2. DMA allocator: page-backed AllocateMaxAddress allocation below 64 GiB. DeviceAddressValid remains FALSE until a platform Map callback succeeds.
3. DMA mapping contract: explicit Map/Unmap callbacks; no MT6895 implementation is supplied.
4. Cache maintenance: direction-aware AArch64 cache operations.
5. UFS DXE: MMIO range checks, bounded UIC/UTRL helper code; entry point remains inert and returns EFI_UNSUPPORTED.
6. Diagnostics: UFSHCI probe, AO clock readback, PDN readback (blocked unless UFS0 ON is explicitly guaranteed), topology audit and UIC transport (disabled by PCD).

## Correctness fix in this increment

The earlier UfsConfigureUtrl implementation used `Utrl.Base`, which is only the EFI physical allocation address. It now requires both `Mapped` and `DeviceAddressValid`, and programs UTRLBA/UTRLBAU from `Utrl.DeviceAddress`. A static audit prevents regression.

The experimental identity mapper previously added in this branch was removed. It merely cast a CPU/EFI address to a device address, which contradicts the v1.13 DMA contract and is not a valid MT6895 DMA backend.

## Safety defaults

- PcdMtkUfsHcBase = 0 and PcdMtkUfsHcSize = 0.
- PcdMtkUfs0PowerDomainOn = FALSE.
- PcdMtkUfsEnableAoClocks = FALSE.
- PcdMtkUfsAllowUicCommands = FALSE.
- UFS DXE entry does not bind or initialize the controller.
- UfsExecScsi returns EFI_UNSUPPORTED; no UTRL doorbell or SCSI request is issued.

## Validation

- The original v1.13 `tools/run_all_checks.sh` passed locally: all static audit scripts, host tests and AArch64 object compiles.
- The updated host tests and DMA mapping tests are committed with a new static audit for UTRL device-address use.
- A full EDK2 platform build, WDK driver build, live UFS enumeration and physical-device boot test have NOT been performed.

## Remaining blockers

1. Identify exact matching Android 16 6.12.81 vendor-kernel source and secure-firmware behavior; public OBLUE 5.10 sources are reference only.
2. Prove UFS0 MTCMOS/RTFF, clock mux/gates, reset and PMIC regulator sequencing.
3. Prove runtime SMMU/bus DMA translation, stream/security configuration and cache coherency; implement a real Map/Unmap backend only from that evidence.
4. Integrate the UFS driver with the real EDK2 platform/ACPI resource tables and verify interrupt routing.
5. Run the read-only UFS probe on hardware, then implement read-only device/descriptor enumeration and Block I/O.
6. Adapt/test the MT6895 Windows Storport miniport against the actual Tank 3 Pro ACPI resources and live UFS LUN geometry.

No TANK_3 UEFI image or Windows storage driver has been built or hardware-tested yet.
