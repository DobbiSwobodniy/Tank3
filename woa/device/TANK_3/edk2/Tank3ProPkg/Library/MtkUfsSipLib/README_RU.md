# MtkUfsSipLib

Reference-only MediaTek UFS SiP ABI wrapper, based on the public MTK 6.12 UFS variant-driver header.

- Function ID: 0xC2000276 (SMC64, SIP owner, function 0x276).
- Argument registers: x0 FID, x1 command, x2 v1, x3 v2, x4 host_id, x5/x6/x7 v3/v4/v5.
- Implemented command helpers: RTFF MTCMOS, reference-clock notification, device reset, crypto control and M-PHY backup/restore.
- The library checks the command bit and host ID range.
- Actual calls are blocked unless PcdMtkUfsAllowSipCalls is TRUE. The checked-in DEC/DSC set it to FALSE.
- MtkUfsDxeEntryPoint only calls MtkUfsSipBuildArgs; it never invokes ArmCallSmc.

This ABI was cross-checked against a public MT6993 Android 16 driver reference and the Tank 3 Pro vendor_boot module metadata. Exact source/firmware identity for Tank 3 Pro is not established. Do not enable the PCD until the matching secure-firmware behavior is confirmed.
