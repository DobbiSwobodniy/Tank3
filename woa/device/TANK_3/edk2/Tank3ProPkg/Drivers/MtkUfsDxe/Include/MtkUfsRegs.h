#ifndef MTK_UFS_DXE_REGS_H
#define MTK_UFS_DXE_REGS_H
#include <Uefi.h>
#define UFS_REG_CAP       0x00U
#define UFS_REG_IS        0x20U
#define UFS_REG_HCS       0x30U
#define UFS_REG_HCE       0x34U
#define UFS_REG_UTRLBA    0x50U
#define UFS_REG_UTRLBAU   0x54U
#define UFS_REG_UTRLDBR   0x58U
#define UFS_REG_UTRLCLR   0x5CU
#define UFS_REG_UTRLRSR   0x60U
#define UFS_REG_UICCMD    0x90U
#define UFS_REG_UICARG1   0x94U
#define UFS_REG_UICARG2   0x98U
#define UFS_REG_UICARG3   0x9CU
#define UFS_CAP_64AS      BIT24
#define UFS_HCS_UTRLRDY   BIT1
#define UFS_HCS_UCRDY     BIT3
#define UFS_INT_UCCS      BIT10
#define UFS_UTRLRSR_RUN   BIT0
#define UFS_UTRL_ALIGN    1024U
#define UFS_POLL_LIMIT    100000U
#endif
