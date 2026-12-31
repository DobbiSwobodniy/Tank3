# Tank 3 Pro — Windows 11 ARM64 port status

Target: Unihertz Tank 3 Pro / TANK_3 / MT6895 (Dimensity 8200), Windows 11 ARM64 from internal UFS. The installed Android 16 DTB and firmware are the primary hardware evidence.

## Source baseline recovered

The exact user Library archive Tank3ProWoA_source_v1.13.zip was found and materialized. SHA-256 verified: c4a934cdaabce1c9fa3b7eb2c6b25f9b380b23c00f7c2636de352b03645c40e1. Its EDK2 package, UFS DMA/descriptor implementation, diagnostics and host tests are maintained directly in this repository.

## Repository integration

- Branch: tank3pro-woa-port.
- vendor/Mu-MediaTek: pinned to 1e5dde07dc7a011dc3f4e35e9819f187b165c3d1.
- vendor/MediaTek-WOA-Drivers: pinned to 63eda3ae12957cd1ef4f3242bb6bd9ee18ff3682.
- vendor/OBLUE-MT6895-Common: pinned to 13d7d1a3229e9bfb47fe7814b7254b2eca91233a.
- vendor/OBLUE-TANK3-Device: pinned to 0313d5ce19e4bf2ba71e00aac2827928547bbd71.
- Public OBLUE Tank 3 family kernel branches remain Linux 5.10.x, not the matching Android 16 6.12.81 source.

## Android 16 kernel evidence

The supplied stock vendor_boot contains 214 modules, including MTK UFS, PHY, MT6895 clocks, MT6895 SCPSYS and IOMMU modules. The UFS module vermagic is 6.12.81-android16-6-gca5766f3795d-4k, while boot.img kernel release is 6.12.81-android16-6-g9d97702e6839-ab15827451-4k. The build IDs differ, so this module set is reference evidence only.

The Android 16 DTB UFS node has no id/phys/iommus/dma-coherent properties. The MTK Linux driver defaults host_id to 0 when id is absent. It declares mediatek,ufs-rtff-mtcmos, so secure-world MTCMOS control is part of the Linux reference initialization sequence.

## Current EDK2 implementation

1. UFS descriptor builder: UCD command/response/PRDT layout, UTRD DW6/DW7 encoding, UPIU direction and aperture checks.
2. DMA allocator: page-backed AllocateMaxAddress allocation below 64 GiB. DeviceAddressValid remains FALSE until a platform Map callback succeeds.
3. DMA mapping contract: explicit Map/Unmap callbacks; no MT6895 implementation is supplied.
4. Cache maintenance: direction-aware AArch64 cache operations.
5. UFS descriptor parser: device, unit and geometry descriptors; parses LU2 block size/count with big-endian and overflow checks. It is not yet connected to a Query UPIU transport and has not read real hardware descriptors.
6. UFS DXE: MMIO range checks, bounded UIC/UTRL helper code; entry point remains inert and returns EFI_UNSUPPORTED.
7. Diagnostics: UFSHCI probe, AO clock readback, PDN readback (blocked unless UFS0 ON is explicitly guaranteed), topology audit and UIC transport (disabled by PCD).
8. MtkUfsSipLib models the MTK UFS SMC64 argument layout and MTCMOS/refclk/device-reset/crypto/M-PHY commands. All actual calls are blocked by PcdMtkUfsAllowSipCalls=FALSE.

## Windows Storport miniport audit

The pinned MT6895 reference miniport requires UEFI to leave HCE=1 and HCS.DevicePresent=1; it does not perform PHY, RTFF MTCMOS, regulator or UniPro bring-up. It uses ACPI HID MTKU0001, and Tank 3 Pro needs an ACPI MMIO range 0x112B0000/0x2300 and GSIV 169. Its current fallback maps 0x3000 if ACPI resources are absent, which is too large for the DTB-described window.

The miniport assumes DMA addresses from Storport can be used for UTRL/UTMRL and maps SGL physical addresses with MmMapIoSpace. It also assumes 64-bit DMA and a 4096-byte logical sector size without first validating all controller/LUN capabilities. These are explicit adaptation tasks. The miniport exposes physical LU2 as OS LUN0 and includes a virtual GPT/write-protection policy that must be reviewed.

## Correctness fix

UfsConfigureUtrl requires both Mapped and DeviceAddressValid, checks DeviceAddress alignment/address width, and programs UTRLBA/UTRLBAU from DeviceAddress, never from the EFI physical allocation Base.

The earlier experimental identity mapper was removed. It merely cast a CPU/EFI address to a device address, which is not proof of DMA reachability and contradicts the v1.13 mapping contract.

## Safety defaults

- PcdMtkUfsHcBase = 0 and PcdMtkUfsHcSize = 0.
- PcdMtkUfs0PowerDomainOn = FALSE.
- PcdMtkUfsEnableAoClocks = FALSE.
- PcdMtkUfsAllowUicCommands = FALSE.
- PcdMtkUfsAllowSipCalls = FALSE.
- UFS DXE entry does not bind or initialize the controller.
- UfsExecScsi returns EFI_UNSUPPORTED; no UTRL doorbell or SCSI request is issued.

## Validation

- Local host tests, AArch64 object compilation and UTRL DMA-address static audit pass.
- GitHub Actions source-check workflow passed for commit 6841a75f4734abedb77c60e4116576223a59a67e (including SMC host tests and AArch64 compile).
- The descriptor parser has synthetic host tests and an AArch64 object compile; no real UFS descriptors have been read.
- A full EDK2 platform build, WDK driver build, live UFS enumeration and physical-device boot test have NOT been performed.
- The ACPI ASL template is reference-only and has not been compiled or integrated.

## Remaining blockers

1. Obtain the exact matching Android 16 6.12.81 vendor-kernel source and secure-firmware behavior.
2. Prove UFS0 RTFF MTCMOS, clock mux/gates, reset and PMIC regulator sequencing.
3. Prove runtime SMMU/bus DMA translation, stream/security configuration and cache coherency; implement a real Map/Unmap backend only from that evidence.
4. Integrate the UFS driver with real EDK2 platform/ACPI resource tables and verify interrupt routing.
5. Implement Query UPIU transport and use the descriptor parser to read actual device/LU descriptors.
6. Add UEFI Block I/O/GPT support so firmware can load Windows Boot Manager from the internal UFS.
7. Adapt/test the MT6895 Storport miniport against actual Tank 3 Pro ACPI resources and live UFS LUN geometry.

No TANK_3 UEFI image or Windows storage driver has been built or hardware-tested yet.
