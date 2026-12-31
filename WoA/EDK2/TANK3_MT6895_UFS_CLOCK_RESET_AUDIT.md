# MT6895 UFS clock/reset register audit

## Source

Linux clock-driver patch series:
- Patch: `[PATCH 12/19] clk: mediatek: Add MT6895 UFS clock support`
- Date: 2026-12-07
- URL: https://lkml.rescloud.iu.edu/2612.0/19312.html

This is a proposed Linux patch series, not proof that the driver is merged or enabled in the Tank3 vendor kernel. Use it as register-level corroboration alongside the pinned Tank3 DTS, not as a ready-made Tank3 DXE driver.

## Register behavior described by the patch

For the MT6895 UFS AO and PDN clock blocks:
- clock-gate SET register offset: `0x4`;
- clock-gate CLEAR register offset: `0x8`;
- status is read at offset `0x4` (the patch notes that the vendor driver reads offset `0x0`, which always reads zero);
- gate bits are 0 while UFS transfers data and 1 while idle with clocks gated.

The patch states that the PDN block is inside the UFS0 power domain. When that domain is off, PDN reads return zero and writes are lost; its gates come up open each time the domain is powered on. The patch therefore marks PDN clock control as requiring runtime PM.

The patch also states that:
- UniPro SYS and UFSHCI gates must be parented to `ufs_sel`, not `ufs_haxi_sel`;
- with `ufs_sel` or the UFSHCI gate closed, the first UFSHCI register access hangs the bus;
- closing the other UFS gates or AES UFS FDE selector does not block the HCI register path;
- the UniPro SYS parent follows the other MediaTek SoCs.

## Cross-check against the Tank3 DTS

Pinned Tank3 DTS:
`8849-TANK3-Development/android_kernel_oblue_mt6895` commit `7c10c226b39e45b7fb1d81e9552037caaa999e99`.

The Tank3 DTS declares:
- AO provider base `0x112B8000`, compatible string `mediatek,mt6895-ufs_ao_config`;
- PDN provider base `0x112BC000`, compatible string `mediatek,mt6895-ufs_pdn_cfg`;
- UFS0 shutdown domain on the HCI node;
- AO clock indices 0–5 and PDN clock indices 0–1;
- reset set offset `0x44`, clear offset `0x48`, AO UniPro reset bit 1, PDN crypto bit 0 and HCI bit 1.

The Linux patch uses different provider compatible strings (`mediatek,mt6895-ufscfg-ao` and `mediatek,mt6895-ufscfg-pdn`). Do not blindly transplant its OF match table or assume this naming mismatch is harmless. The register behavior and clock-parent findings are useful corroboration, but provider binding must be reconciled with the actual Tank3 DTS/kernel.

## Safe handoff implications

1. Never probe UFSHCI before proving the UFS0 power domain is on.
2. Never assume a zero read from the PDN block means gates are disabled or enabled; with the domain off the read is not meaningful.
3. Ensure `ufs_sel` and the UFSHCI clock gate are open before the first UFSHCI MMIO access. A failure here can hang the CPU/bus, not merely return an error.
4. Keep AES/FDE clocks separate from the minimal HCI/UniPro path unless the selected storage mode needs them.
5. Do not pulse the resets as a diagnostic. Reset changes can sever the booted storage link and strand firmware without a recovery path.
6. Do not enable DMA based only on the UFS node's lack of an `iommus` property. Prove stream routing, address translation, cache coherency and the memory aperture independently.
7. Prefer a verified LK-to-DXE handoff with the existing controller/link left intact. If that cannot be demonstrated, stop rather than invent a power/clock sequence.

## Current implementation state

The Tank3 UEFI probe still validates only the GCD resource and does not touch the UFS controller or clock/reset registers. The Windows Storport prototype still has controller handoff and DMA disabled. No clock/reset writes are implemented or authorized yet.

## Patch source

https://lkml.rescloud.iu.edu/2612.0/19312.html
