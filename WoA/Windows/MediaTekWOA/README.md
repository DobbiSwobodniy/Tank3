# Tank 3 Pro MT6895 Storport port (development snapshot)

This directory contains a local adaptation of the pinned upstream MediaTek-WOA
MT6895 Storport miniport.

Upstream:
- Repository: https://github.com/MediaTek-WOA/MediaTek-WOA-Drivers
- Commit: 63eda3ae12957cd1ef4f3242bb6bd9ee18ff3682
- Source: `soc/mt6895/mtkufs/mtkufs.c`
- ABI support header: `common/include/win_wdm.h`

## Current state: fail-closed integration prototype

- ACPI MMIO resource is required; the source no longer falls back to a hard-coded
  physical address and requires base `0x112B0000`, length at least `0x2300`.
- FindAdapter maps the validated resource but does not read UFSHCI registers.
- Storport DMA allocation and physical-address assumptions are disabled.
- HwInitialize reports a deferred, not-ready controller without touching MMIO.
- Interrupt, reset, and I/O paths are guarded while
  `TANK3_ENABLE_CONTROLLER_HANDOFF=0`.
- INF is development-only and has no production signing/catalog.

This is intentionally **not yet a functional storage driver**. It is a safe
integration base to validate ARM64 compilation, ACPI resource discovery and
driver loading without issuing UFS commands.

## Required before enabling controller handoff

1. Implement MT6895 UFS0 power-domain, AO/PDN clock mux/gate and reset sequencing
   in UEFI using verified device-tree/kernel data.
2. Define and test UEFI-to-Windows controller ownership and ring shutdown.
3. Prove the SMMU/IOMMU DMA mapping and cache-coherency contract. Do not infer
   that Storport physical addresses are device DMA addresses.
4. Add a UEFI-published ACPI resource descriptor and verify the actual translated
   resource on device.
5. Add read-only command whitelist (INQUIRY, TEST UNIT READY, REPORT LUNS,
   READ CAPACITY(16), READ(10/16)); reject every mutating SCSI command.
6. Only then enable a one-slot, one-request-at-a-time DMA path and test on
   hardware with Android partitions protected.

## Safety

Do not install this development INF on the phone yet. Do not enable the
compile-time handoff flag. Do not issue WRITE, UNMAP, FORMAT, SECURITY PROTOCOL
OUT, or reset commands. No Windows UFS enumeration or successful I/O is claimed.

## Compile check result (2026-12-31)

GitHub Actions run #2 completed successfully:
- Run: https://github.com/DobbiSwobodniy/Tank3/actions/runs/53036913139
- Result: ARM64 COFF object compilation succeeded with Clang 18.
- Artifact: `tank3-mtkufs-arm64-object-compile-check`
- Artifact size: 3,276 bytes.

This is only a compiler/syntax milestone. The artifact is an ARM64 COFF object
(`.obj`), not a linked `.sys`, not a signed driver package, and not proof of
UFS hardware operation. The compile guards remain fail-closed.
