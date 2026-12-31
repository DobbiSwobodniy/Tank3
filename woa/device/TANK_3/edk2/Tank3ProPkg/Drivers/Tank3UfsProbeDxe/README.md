# Tank3UfsProbeDxe

A diagnostic DXE driver for the Tank 3 Pro UFSHCI block at the platform PCD base.

Safety contract:
- MMIO reads only.
- No clock, regulator, power-domain, PHY, or reset changes.
- No writes to UFSHCI registers.
- No DMA allocation or mapping.
- No UTRL/UTMRL doorbell writes.
- No UIC commands, NOP, QUERY, or SCSI requests.

It logs CAP, VER, IS/IE, HCS/HCE, UTRL/UTMRL base and doorbell state, and MediaTek XOUFS/REFCLK registers. The probe is intended to be added to a diagnostic build before any active UFS initialization. It is not a storage driver and does not make Windows bootable.

Add this INF to the Tank3Pro platform DSC only after the platform package exists and PcdUfsHostControllerBase is set to the verified Tank 3 Pro address.
