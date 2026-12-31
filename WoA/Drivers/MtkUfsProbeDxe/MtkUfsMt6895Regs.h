/** @file
  MT6895 UFS register definitions confirmed from the Linux MT6895 UFS clock
  support patch dated 2026-12-07 and upstream MediaTek UFSHCI definitions.

  Block-relative offsets only. Physical AO/PDN block bases and UFS0 power-domain
  control must come from the Tank 3 Pro Android 16 DTB/firmware and are
  intentionally not guessed here.

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/
#pragma once

#include <Uefi.h>

// Standard UFSHCI register offsets.
#define MTK_UFS_REG_CAP                    0x0000
#define MTK_UFS_REG_VER                    0x0008
#define MTK_UFS_REG_HCS                    0x0030
#define MTK_UFS_REG_HCE                    0x0034

// MediaTek UFS vendor-specific register offsets.
#define MTK_UFS_REG_XOUFS_CTRL             0x0140
#define MTK_UFS_REG_REFCLK_CTRL            0x0144
#define MTK_UFS_REG_MMIO_OTSD_CTRL         0x014C
#define MTK_UFS_REG_MMIO_OPT_CTRL_0        0x0160
#define MTK_UFS_REG_EXTREG                 0x2100
#define MTK_UFS_REG_MPHYCTRL               0x2200
#define MTK_UFS_REG_IP_VERSION             0x2240
#define MTK_UFS_REG_REJECT_MON             0x22AC
#define MTK_UFS_REG_DEBUG_SEL              0x22C0
#define MTK_UFS_REG_PROBE                  0x22C8

// MT6895 UFS AO/PDN clock-gate register layout (block-relative).
#define MT6895_UFS_CG_SET_OFFSET           0x0004
#define MT6895_UFS_CG_CLEAR_OFFSET         0x0008
#define MT6895_UFS_CG_STATUS_OFFSET        0x0004

// AO clock-gate bits, from the MT6895 clock driver.
#define MT6895_UFSAO_UNIPRO_TX_SYM_BIT      0
#define MT6895_UFSAO_UNIPRO_RX_SYM0_BIT     1
#define MT6895_UFSAO_UNIPRO_RX_SYM1_BIT     2
#define MT6895_UFSAO_UNIPRO_SYS_BIT         3
#define MT6895_UFSAO_UNIPRO_SAP_BIT         4
#define MT6895_UFSAO_PHY_SAP_BIT            8

// PDN clock-gate bits. Access requires the UFS0 power domain to be ON.
#define MT6895_UFSPDN_UFSHCI_UFS_BIT        0
#define MT6895_UFSPDN_UFSHCI_AES_BIT        1

// Reset register bank offset from the MT6895 UFS clock/reset patch.
// Reset index-to-bit mapping must be imported from the matching DT binding
// header before implementing reset writes.
#define MT6895_UFS_RESET_SET_OFFSET         0x0044

// REFCLK_CTRL fields from the MediaTek UFS host driver.
#define MTK_UFS_REFCLK_REQUEST              BIT0
#define MTK_UFS_REFCLK_ACK                  BIT1
