/* SPDX-License-Identifier: BSD-2-Clause-Patent */
#ifndef MTK_UFS_CLOCK_TOPOLOGY_H_
#define MTK_UFS_CLOCK_TOPOLOGY_H
#include <Uefi.h>
typedef struct {
  CONST CHAR8  *Name;
  CONST CHAR8  *Parent;
  UINT8        GateBit;
  BOOLEAN      IsPdn;
} MTK_UFS_CLOCK_DESC;
STATIC CONST MTK_UFS_CLOCK_DESC mMtkUfsClockTopology[] = {
  { "phy_tx_sym",  "clk26m",          0, FALSE },
  { "phy_rx_sym0", "clk26m",          1, FALSE },
  { "phy_rx_sym1", "clk26m",          2, FALSE },
  { "unipro_sys",  "ufs_sel",         3, FALSE },
  { "unipro_sap",  "clk26m",          4, FALSE },
  { "phy_sap",     "clk26m",          8, FALSE },
  { "ufs_ck",      "UFS0-domain",     0, TRUE  },
  { "ufs_fde_ck",  "UFS0-domain",     1, TRUE  },
  { "ufshci_ufs",  "ufs_sel",         0, TRUE  },
  { "ufshci_aes",  "aes_ufsfde_sel",  1, TRUE  },
};
#define MTK_UFS_CLOCK_TOPOLOGY_COUNT (sizeof (mMtkUfsClockTopology) / sizeof (mMtkUfsClockTopology[0]))
#define MTK_UFS_AO_RESET_SET_OFFSET       0x44U
#define MTK_UFS_AO_RESET_CLR_OFFSET       0x48U
#define MTK_UFS_AO_UNIPRO_RESET_ID        0U
#define MTK_UFS_PDN_CRYPTO_RESET_ID       0U
#define MTK_UFS_PDN_HCI_RESET_ID          1U
#define MTK_UFS_TOPCKGEN_UFS_FDE_MUX_ID   49U
#define MTK_UFS_TOPCKGEN_UFS_MUX_ID       50U
#endif
