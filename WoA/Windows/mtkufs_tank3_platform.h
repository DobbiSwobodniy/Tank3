/** @file
  Tank 3 Pro MT6895 platform contract for the Windows Storport miniport.

  This header intentionally contains only validated platform constants and
  fail-closed policy defaults. It does not initialize clocks, power, reset,
  DMA or UFS hardware.

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

#ifndef TANK3_MTKUFS_PLATFORM_H_
#define TANK3_MTKUFS_PLATFORM_H_

/* Tank3 DTS values; re-check the Android 16 target ACPI/GIC handoff before use. */
#define TANK3_UFSHCI_PHYS_BASE       0x112B0000ULL
#define TANK3_UFSHCI_MMIO_LENGTH     0x2300UL
/* Pinned Tank3 DTS: GIC_SPI 137, level-high => GIC INTID / GSIV 169. */
#define TANK3_UFSHCI_GSIV_CANDIDATE  169UL

/*
 * ACPI resources are authoritative at runtime. These constants are validation
 * expectations only; the miniport must map the translated resource supplied
 * by PnP and must not map this physical address as a fallback.
 */
#define TANK3_UFS_REQUIRE_ACPI_MMIO_RESOURCE  1
#define TANK3_UFS_ALLOW_HARDCODED_MMIO        0

/* Android 16 DTB sets mediatek,ufs-disable-mcq: use legacy UTP lists only. */
#define TANK3_UFS_ENABLE_MCQ                   0

/* Until UEFI ownership and SMMU/DMA translation are verified, fail closed. */
#define TANK3_UFS_ENABLE_DMA                   0
#define TANK3_UFS_ENABLE_TRANSFER_DOORBELL     0
#define TANK3_UFS_ENABLE_WRITE_COMMANDS        0
#define TANK3_UFS_ENABLE_CONTROLLER_RESET      0
#define TANK3_UFS_ENABLE_GPT_VIRTUALIZATION    0
#define TANK3_UFS_ASSUME_4K_LOGICAL_SECTOR     0

/* First-pass bring-up is serialized; queue depth must remain one. */
#define TANK3_UFS_INITIAL_QUEUE_DEPTH          1UL
#define TANK3_UFS_INITIAL_MAX_TRANSFER         4096UL

/*
 * A future ACPI resource validator must enforce:
 *   - exactly one memory resource covering [base, base + 0x2300);
 *   - translated physical start == TANK3_UFSHCI_PHYS_BASE;
 *   - resource length >= TANK3_UFSHCI_MMIO_LENGTH;
 *   - one level-high interrupt resource with GSIV 169, then cross-checked
 *     against the target firmware's ACPI GIC tables and interrupt routing.
 * No MMIO read is permitted until UEFI handoff says the UFS0 domain and
 * required AO/PDN clocks are active and the controller is owned by Windows.
 */

#endif /* TANK3_MTKUFS_PLATFORM_H_ */
