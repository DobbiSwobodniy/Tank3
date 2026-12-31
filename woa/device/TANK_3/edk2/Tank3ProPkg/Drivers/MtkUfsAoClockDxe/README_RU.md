# MT6895 UFS AO clock gate probe

Read-only by default. The optional CLR write is disabled by PcdMtkUfsEnableAoClocks=FALSE. It only opens the six AO gates; it does not touch PDN, power domains, muxes, TOPCKGEN, PHY or UFSHCI. Do not enable the write PCD without a verified platform sequence.
