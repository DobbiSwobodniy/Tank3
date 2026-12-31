# MT6895 UEFI UFS driver audit — Tank 3 Pro

Date: 2026-12-31
Target: Unihertz Tank 3 Pro / TANK_3 / MT6895 / Android 16 base.

## Newly identified upstream implementation

Repository: https://github.com/MediaTek-WOA/Mu-MediaTek
Branch inspected: `main`
Relevant sources:
- `Silicon/MediaTek/MT6895Pkg/Drivers/MtkUfsDxe/MtkUfsDxe.c`
- `Silicon/MediaTek/MT6895Pkg/Drivers/MtkUfsDxe/MtkUfsDxe.inf`
- `Silicon/MediaTek/MT6895Pkg/Drivers/MtkUfsPassThruDxe/*`
- `Silicon/MediaTek/MT6895Pkg/Drivers/MtkUfsDiagDxe/MtkUfsDiagDxe.c`
- `Silicon/MediaTek/MT6895Pkg/MT6895Pkg.dec`

The DXE driver produces `EDKII_UFS_HOST_CONTROLLER_PROTOCOL` and
`EDKII_UFS_HC_PLATFORM_PROTOCOL`; the generic UFS Pass Thru driver consumes
those protocols. This is a more appropriate UEFI foundation than writing a
new UFSHCI implementation from scratch.

## What the upstream MT6895 DXE driver actually assumes

Its source comments describe the pearl/MT6895 board:
- LK has already brought up UFS PHY, clocks and UniPro link.
- The device-tree for that board omits clocks, resets and PHY.
- The driver nevertheless performs MediaTek-specific operations: XOUFS_CTRL
  CLK_CG, reference-clock request/ack, SMC device reset, HCE cycle, UniPro
  pre-link operations, and post-link auto-hibernate setup.
- It assumes identity DMA mapping and says the controller is not behind a
  programmed IOMMU on that platform.
- It fixes UFS descriptors below 4 GiB and clears HCI 64-bit addressing.

These are upstream board assumptions, not verified Tank 3 Pro facts. In
particular, the SMC service ID `0xC2000276`, reset operation `0x2`, REFCLK
semantics, UniPro sequence, and identity-DMA assumption must not be executed
on Tank 3 Pro until checked against its Android 16 DTB, LK/ATF implementation,
and memory/IOMMU map.

## PCD and ACPI integration observations

- Upstream `MT6895Pkg.dec` declares
  `PcdUfsHostControllerBase` with default value zero (disabled).
- The Tank 3 Pro Android 16 device-tree audit records UFSHCI base
  `0x112B0000`, size `0x2300`.
- Existing candidate GSIV 169 is not yet verified against the Tank 3 Pro
  interrupt node and ACPI GIC translation. Do not publish it in an SSDT yet.
- The upstream Xiaomi yuechu DSDT inspected in this pass does not yet contain
  a UFS device node; it is not a ready-made Tank 3 ACPI description.

## Architecture decision

Use the following chain:
1. Tank3-specific UEFI platform integration (power/clock/reset prerequisites
   and explicit ownership handoff).
2. MT6895 UFS DXE host-controller protocol implementation, adapted only after
   validating the platform-specific assumptions above.
3. Generic EDK2 UFS Pass Thru + Block I/O for pre-ExitBootServices diagnostics.
4. ACPI device/resource publication for Windows.
5. The local MediaTek-WOA Storport miniport, with read-only command policy,
   after Windows receives the controller and DMA contract.

The UEFI diagnostic application from upstream contains destructive file and
raw-write tests. It is not to be added to Tank3 boot flow or run against the
phone's internal UFS.

## Immediate implementation tasks

- Import the MT6895 DXE driver and generic pass-thru source as pinned upstream
  references into the project, preserving SPDX headers and provenance.
- Create a Tank3-specific PCD override for UFSHCI base `0x112B0000`; do not
  set the PCD in a generic shared package.
- Add a Tank3 platform policy layer which refuses to call the SMC reset path
  until LK/ATF support is verified.
- Establish exact UFS0 power-domain and AO/PDN clock controller resources from
  Tank3 DTB/kernel before MMIO or clock writes.
- Confirm IOMMU/SMMU routing and DMA mask before any UFS DMA.
- Verify GIC interrupt mapping before adding an ACPI interrupt resource.

## Relationship to the Windows Storport port

The local Storport source is a fail-closed prototype:
- it requires the Tank3 ACPI MMIO range;
- it does not read UFSHCI registers in FindAdapter;
- DMA allocation and ring startup are disabled;
- it does not issue SCSI commands;
- its compile-time handoff flag remains zero.

A successful compile of a COFF object is not a functional SYS driver and is
not hardware validation. No internal UFS I/O is claimed.
