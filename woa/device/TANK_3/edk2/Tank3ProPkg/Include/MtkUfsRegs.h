#ifndef TANK3_MTK_UFS_REGS_H
#define TANK3_MTK_UFS_REGS_H
/* JEDEC UFSHCI standard registers. Not MediaTek wrapper/PHY registers. */
#define UFSHCI_REG_CAP          0x00U
#define UFSHCI_REG_VER          0x08U
#define UFSHCI_REG_AHIT         0x18U
#define UFSHCI_REG_IS           0x20U
#define UFSHCI_REG_IE           0x24U
#define UFSHCI_REG_HCS          0x30U
#define UFSHCI_REG_HCE          0x34U
#define UFSHCI_REG_UTRIACR      0x4CU
#define UFSHCI_REG_UTRLBA       0x50U
#define UFSHCI_REG_UTRLBAU      0x54U
#define UFSHCI_REG_UTRLDBR      0x58U
#define UFSHCI_REG_UTRLCLR      0x5CU
#define UFSHCI_REG_UTRLRSR      0x60U
#define UFSHCI_REG_UTRLCNR      0x64U
#define UFSHCI_REG_UTMRLBA      0x70U
#define UFSHCI_REG_UTMRLBAU     0x74U
#define UFSHCI_REG_UTMRLDBR     0x78U
#define UFSHCI_REG_UTMRLCLR     0x7CU
#define UFSHCI_REG_UTMRLRSR     0x80U
#define UFSHCI_REG_UTMRLCNR     0x84U
#define UFSHCI_REG_UICCMD       0x90U
#define UFSHCI_REG_UICARG1      0x94U
#define UFSHCI_REG_UICARG2      0x98U
#define UFSHCI_REG_UICARG3      0x9CU
#define UFSHCI_REG_LAST_PROBED  UFSHCI_REG_HCE
#define UFSHCI_MIN_MMIO_SIZE    (UFSHCI_REG_LAST_PROBED + sizeof(UINT32))
#define UFSHCI_CAP_NUTRS_MASK   0x0000001FU
#define UFSHCI_CAP_NUTMRS_SHIFT 16U
#define UFSHCI_CAP_NUTMRS_MASK  (0x00000007U << UFSHCI_CAP_NUTMRS_SHIFT)
#define UFSHCI_CAP_64AS         (1U << 24)
#define UFSHCI_CAP_OODDS        (1U << 25)
#define UFSHCI_CAP_UTRLCLR      (1U << 26)
#define UFSHCI_CAP_UTMRLCLR     (1U << 27)
#define UFSHCI_HCS_DP           (1U << 0)
#define UFSHCI_HCS_UTRLRDY      (1U << 1)
#define UFSHCI_HCS_UTMRLRDY     (1U << 2)
#define UFSHCI_HCS_UCRDY        (1U << 3)
#define UFSHCI_HCS_UTRLDBR      (1U << 8)
#define UFSHCI_HCS_UTMRLDBR     (1U << 9)
#define UFSHCI_HCE_ENABLE       (1U << 0)
#define UFS_UIC_CMD_DME_GET             0x01U
#define UFS_UIC_CMD_DME_SET             0x02U
#define UFS_UIC_CMD_DME_PEER_GET        0x03U
#define UFS_UIC_CMD_DME_PEER_SET        0x04U
#define UFS_UIC_CMD_DME_POWERON         0x10U
#define UFS_UIC_CMD_DME_POWEROFF        0x11U
#define UFS_UIC_CMD_DME_ENABLE          0x12U
#define UFS_UIC_CMD_DME_RESET           0x14U
#define UFS_UIC_CMD_DME_ENDPOINTRESET   0x15U
#define UFS_UIC_CMD_DME_LINKSTARTUP     0x16U
#define UFS_UIC_CMD_DME_HIBERNATE_ENTER 0x17U
#define UFS_UIC_CMD_DME_HIBERNATE_EXIT  0x18U
#define UFS_UIC_CMD_DME_TEST_MODE       0x1AU
#endif
