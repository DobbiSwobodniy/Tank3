# MT6895 UFS bring-up — Tank 3 Pro

Target: Unihertz Tank 3 Pro / TANK_3 / MediaTek MT6895 (Dimensity 8200), Android 16 DTB.

## Current verified platform facts

- Candidate UFSHCI MMIO: `0x112B0000`, length `0x2300` (from the saved Android 16 DTB analysis).
- Candidate interrupt: GSIV 169 (needs final cross-check against the selected DTB node before wiring an interrupt handler).
- UFS0 power-domain / AO / PDN sequencing is required; do not treat the HCI base address alone as sufficient to access the controller.
- MT6895 AO/PDN clock gate register offsets and gate bit positions are documented in the Linux patch linked below.
- AO clock gate register offsets: SET `0x4`, CLEAR `0x8`, STATUS `0x4`.
- AO gate bits: UniPro TX symbol 0, RX symbol0 1, RX symbol1 2, UniPro SYS 3, UniPro SAP 4, PHY SAP 8.
- PDN gate bits: UFSHCI 0, UFSHCI AES 1.
- PDN block belongs to UFS0 power domain. Its registers read as zero and writes are lost when that domain is off; register access must be protected by a real power-domain/runtime-PM equivalent.
- UFS reset set-register offset: `0x44`. Reset index-to-bit mapping is not yet incorporated; no reset writes are implemented.

## Critical bus-safety finding

The MT6895 clock patch explains that the UFSHCI bus can hang on the first MMIO access if `ufs_sel` or the UFSHCI gate is closed. The PDN gate registers themselves are inaccessible unless UFS0 is powered on. Therefore the original generic probe strategy of immediately reading CAP/VER/HCS/HCE was unsafe.

The current `MtkUfsProbeDxe` has been changed to:
1. Validate only the UEFI GCD classification of the candidate HCI range.
2. Refuse all HCI register reads by default.
3. Return `EFI_NOT_READY` until a board-specific UFS power/clock provider is implemented.

This is intentional. It prevents a diagnostic DXE module from hanging the phone during early boot.

## Source evidence

- MT6895 UFS AO/PDN clock and reset driver patch, 2026-12-07: https://lkml.indiana.edu/hypermail/linux/kernel/2612.0/19312.html
- Linux MediaTek UFS vendor register definitions: https://github.com/torvalds/linux/blob/master/drivers/ufs/host/ufs-mediatek.h
- Linux MediaTek UFS host driver: https://github.com/torvalds/linux/blob/master/drivers/ufs/host/ufs-mediatek.c
- EDK2 UFS HC protocol: https://github.com/tianocore/edk2/blob/master/MdeModulePkg/Include/Protocol/UfsHostController.h

## Remaining work

1. Confirm the firmware/ATF RTFF MTCMOS contract and whether LK leaves UFS power, clocks, PHY and link active for UEFI. Do not infer secure-firmware behavior from another MT6895 board.
2. Implement an MT6895-specific UFS0 power-domain and clock provider, including parent muxes (`ufs_sel`, `aes_ufsfde_sel`) and safe AO/PDN access sequencing.
3. Import the reset ID/bit mappings from the matching MT6895 reset binding and confirm polarity/semantics before enabling reset control.
4. Only then enable UFSHCI register probing and confirm CAP/VER/HCS/HCE/IP version.
5. Implement M-PHY initialization and UFS link startup.
6. Implement an SoC-specific `EDKII_UFS_HOST_CONTROLLER_PROTOCOL` provider, including DMA mapping/coherency and cache maintenance.
7. Connect EDK2 UFS Pass Thru, SCSI bus and Block I/O drivers after link and DMA are proven.

## Explicit non-goals at this stage

- No raw AO/PDN/PMIC writes.
- No reset toggling.
- No unverified DMA or SMMU bypass.
- No disk writes or partition changes.
- No claim that Windows can yet see the UFS device.

The module is a diagnostic scaffold, not a working UFS storage driver. A successful build alone will not establish hardware support.


The exact Android 16 binary DTB is audited by `WoA/EDK2/tools/inspect_tank3_ufs_dtb.py`; the probe remains GCD-only and does not access UFS hardware.


## Build toolchain note

Current EDK2 `master` removed the deprecated `GCC5` toolchain tag. The CI now uses `-t GCC` and `GCC_AARCH64_PREFIX=aarch64-linux-gnu-`. The previous DXE build failure was a CI toolchain-tag mismatch (`[GCC5] not defined`), not a C compilation diagnostic. The corrected workflow has been committed; its execution still needs a fresh Actions run before the DXE artifact can be called successful.
