# MediaTek-WOA upstream audit for Tank 3 Pro

Audit date: 2026-12-31
Target: Unihertz Tank 3 Pro / TANK_3 / MT6895 / Android 16 / Windows 11 ARM64.

## Repository discovery

The repository already contains a separate branch, `tank3pro-woa-port`, which pins the upstream submodule:

- Path: `vendor/MediaTek-WOA-Drivers`
- URL: https://github.com/MediaTek-WOA/MediaTek-WOA-Drivers.git
- Pinned commit: `63eda3ae12957cd1ef4f3242bb6bd9ee18ff3682`

The submodule is declared in `.gitmodules` on `tank3pro-woa-port`. It is not present in the current `Tank3ProWoA` branch tree. The main branch is unchanged.

## Relevant upstream code found

- `soc/mt6895/mtkufs/mtkufs.c`
- `soc/mt6895/mtkufs/mtkufs.inf`

The INF identifies an ARM64 Windows Storport miniport for ACPI IDs `ACPI\\MTKU0001` and `ACPI\\VEN_MTKU&DEV_0001`.

The C source describes UFSHCI 3.1, 32-slot UTRL, UPIU/PRDT structures, Storport integration, SCSI request handling, and a bounce-buffer path.

## Critical integration constraints

This is not a standalone UEFI driver and is not sufficient to initialize the Tank 3 Pro UFS controller.

The miniport source explicitly expects UEFI to have already initialized the PHY/power/UniPro link and left HCE enabled and the device present. Therefore it must not be used as a substitute for the MT6895 UEFI bring-up work.

The upstream implementation also contains board/OS policy that requires review before reuse:

- 4096-byte GPT sector assumptions;
- physical LU2 exposure as OS LUN0;
- virtual GPT overlay and write-protection policy;
- Storport DMA address and SGL assumptions;
- fixed queue/ring and capability assumptions.

These are audit findings, not validated behavior on the Tank 3 Pro.

## Recommended reuse boundary

Reuse as reference material:
- UFSHCI register and descriptor definitions after cross-checking;
- UPIU/PRDT packing patterns;
- Storport adapter/miniport integration structure;
- ACPI ID and resource contract, after adapting the ACPI resources to Tank 3 Pro.

Do not copy or enable without Tank 3 Pro evidence:
- assumed DMA physical-to-device address identity;
- assumed 64-bit DMA support;
- hard-coded 4 KiB logical sector size;
- GPT virtualization/write policy;
- any PHY, clock, reset, PMIC or secure-monitor sequence.

## Tank 3 Pro-specific known resources

The Android 16 DTB audit records:
- UFSHCI MMIO: `0x112B0000`, length `0x2300`;
- interrupt: GSIV 169;
- clocks: ten UFS/UniPro/PHY/FDE clock references;
- resets: `unipro_rst`, `crypto_rst`, `hci_rst`;
- supplies: `vcc`, `vccq`, `vccq2`;
- no `iommus`, `dma-coherent`, `phys`, or explicit `id` property.

The exact Android 16 kernel source and runtime DMA/SMMU behavior remain unverified.

## Next steps

1. Keep the upstream submodule pinned; do not blindly merge the whole `tank3pro-woa-port` branch into `Tank3ProWoA`.
2. Build a comparison matrix for upstream Storport versus the Tank 3 Pro device-specific UFS state machine.
3. Reuse safe protocol/layout code in the local EDK2 package, preserving its disabled-by-default hardware access.
4. Implement and validate the UEFI power/clock/secure-firmware handoff and DMA mapping before exposing Block I/O.
5. Adapt the Storport miniport only after real UEFI enumeration and live UFS descriptors are available.

No Windows driver binary or bootable UEFI image is claimed by this audit.
