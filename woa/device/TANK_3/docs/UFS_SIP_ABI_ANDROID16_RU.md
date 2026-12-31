# Android 16 MT6895 UFS SiP ABI and init sequence

## Evidence

- Exact user stock UFS module: ufs-mediatek-mod.ko from Android 16 vendor_boot.
- The module is byte-for-byte identical to the OBLUE Android 16 prebuilt package.
- AArch64 disassembly of ufs_mtk_init, ufs_mtk_hce_enable_notify, ufs_mtk_device_reset, ufs_mtk_mphy_power_on and ufs_mtk_setup_ref_clk was inspected.
- Shared ABI cross-check: oppo-source/android_kernel_modules_and_devicetree_oppo_mt6993, branch oppo/mt6993_b_16.0.0_find_x9, commit 4d505a4292dab3176a45fec66dc85debc362e24c, files ufs-mediatek-sip.h and ufs-mediatek.c. This is a different SoC/platform; only the common SMC ABI is used.

## SMC ABI

Function ID: 0xC2000276 (SMC64).

| Register | Meaning |
|---|---|
| x0 | Function ID |
| x1 | command bit |
| x2 | v1 |
| x3 | v2 |
| x4 | host_id |
| x5/x6/x7 | v3/v4/v5 |
| returned a0 | status (zero means success) |
| returned a1 | result data for GET_VCC_NUM |

| Command | Bit | Operation |
|---|---:|---|
| VA09_PWR_CTRL | 0x001 | Secure VA09 regulator control |
| DEVICE_RESET | 0x002 | UFS device reset line |
| CRYPTO_CTRL | 0x004 | Inline crypto control |
| REF_CLK_NOTIFICATION | 0x008 | Refclk notification |
| SRAM_PWR_CTRL | 0x020 | UFS SRAM power |
| GET_VCC_NUM | 0x040 | Returns VCC selection in a1 |
| DEVICE_PWR_CTRL | 0x080 | Device/VSX low-power control; v2 is UFS spec version |
| MPHY_CTRL | 0x100 | M-PHY backup/restore |
| MTCMOS_CTRL | 0x200 | RTFF MTCMOS control |
| RPMB_KEY | 0x400 | RPMB key operation, host 0 |

## Confirmed Linux sequence from the exact module

- Probe: after ufshcd_pltfrm_init, DEVICE_PWR_CTRL (0x80) is called with v1=1.
- HCE enable: reset controls are asserted, delayed, then deasserted. If M-PHY is bound, MPHY_CTRL (0x100) is called with restore operation 1. If inline crypto is enabled, CRYPTO_CTRL (0x04) is called with enable 1.
- Device reset: DEVICE_RESET (0x02) is called low (0), then high (1), with delays.
- Refclk: REF_CLK_NOTIFICATION (0x08) PRE_CHANGE (v2=0), write REFCLK_REQUEST or RELEASE at UFSHCI register offset 0x144, wait for ACK, then POST_CHANGE (v2=1).
- VCC selection: GET_VCC_NUM (0x40) is conditional on mediatek,ufs-vcc-by-num; the selected VCC is returned in a1.
- UFS suspend/resume: SRAM_PWR_CTRL (0x20) receives off/on. Device reset low may be issued as part of the suspend path.
- System/runtime low-power: DEVICE_PWR_CTRL (0x80) receives v1=0 on suspend and v1=1 on resume.
- RTFF MTCMOS: when the RTFF flag is set, MTCMOS_CTRL (0x200) receives v1=0 on system/runtime suspend and v1=1 on system/runtime resume. The observed stock module does not issue this command during initial probe/init.
- VA09: VA09_PWR_CTRL (0x01) is used only when an M-PHY and VA09 regulator are present.

## Tank 3 Pro DTB implications

- mediatek,ufs-rtff-mtcmos is present: the MTCMOS power-off/on operation is part of the Linux system/runtime suspend-resume path; the observed module does not call it during initial probe/init.
- No phys property: the Linux driver permits -ENODEV and runs with an unbound M-PHY. The M-PHY restore and VA09 paths should therefore be skipped.
- No VA09 supply property and no mediatek,ufs-vcc-by-num property: VA09 and GET_VCC_NUM should be skipped.
- host_id defaults to 0 because the UFS node has no id property.
- UFSHCI MMIO is 0x112B0000 + 0x2300; resets are unipro_rst, crypto_rst and hci_rst; ten clock references and three supplies are present.

## Implementation status

MtkUfsSipLib models the complete command bit set, argument register layout and returned registers. Host tests mock ArmCallSmc. PcdMtkUfsAllowSipCalls defaults to FALSE, so no SMC call is issued.

Do not replay this sequence on hardware yet. The exact Android 16 6.12.81 vendor-kernel source, secure monitor implementation, power-domain ownership and bootloader handoff state remain unverified. The UFS DXE entry point remains inert; no MMIO, SMC, reset, clock or UTRL doorbell operation is enabled.
