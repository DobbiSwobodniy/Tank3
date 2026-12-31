# MT6895 Storport miniport port — Tank 3 Pro

Status: phase 1 source audit and platform contract (not a working driver yet).
Target: Unihertz Tank 3 Pro / TANK_3 / MT6895 / Windows 11 ARM64.

## Upstream pinned input

- Repository: https://github.com/MediaTek-WOA/MediaTek-WOA-Drivers
- Commit: 63eda3ae12957cd1ef4f3242bb6bd9ee18ff3682
- Source: `soc/mt6895/mtkufs/mtkufs.c`
- INF: `soc/mt6895/mtkufs/mtkufs.inf`

The upstream source is a useful Storport/UFSHCI protocol reference, but it is not safe to deploy unchanged on this phone.

## Confirmed integration blockers from source inspection

1. **MMIO fallback and length mismatch.** `MtkUfsFindAdapter` falls back to physical address `0x112B0000` when no access range is supplied and requests `0x3000` bytes. Tank 3 Pro Android 16 DTB evidence records `0x112B0000` with length `0x2300`. The miniport must consume the ACPI translated resource, reject missing/short resources, and never silently substitute a physical address.
2. **MMIO is touched too early.** `MtkUfsFindAdapter` reads VER/HCE/HCS immediately after mapping. MT6895 needs UFS0 power and AO/PDN clocks active first; a gated HCI bus can hang. The UEFI platform handoff must be positively verified before the first read.
3. **DMA is not yet proven.** Upstream assumes a DMA region returned by Storport can be used directly by the UFS controller. Tank3's IOMMU/SMMU and DMA address translation/coherency contract has not been demonstrated. Do not advertise 64-bit DMA or ring doorbells until this is proven.
4. **The source assumes a 4 KiB logical sector.** `UFS_GPT_SECTOR_SIZE=4096` is used by GPT virtualization. Tank 3 Pro LU logical block size must be read from READ CAPACITY(16), not assumed.
5. **The source changes storage visibility and write policy.** It redirects physical LU2 to OS LUN0, virtualizes GPT, and applies a write allow-list. These policies are not part of initial hardware bring-up and must be removed/disabled in the first engineering build.
6. **UEFI ring ownership is not defined.** Upstream stops UTRL/UTMRL and replaces their bases. We need an explicit UEFI-to-Windows handoff, quiescence and ownership contract; merely observing HCE=1 and DP=1 is insufficient.
7. **Reset and power callbacks need platform semantics.** ResetBus currently clears the transfer list in a way that requires review; it must not reset the PHY or power domain without a platform implementation.

## Tank 3 Pro platform facts currently available

- UFSHCI base: `0x112B0000`.
- Android 16 DTB window length: `0x2300`.
- Candidate interrupt: GSIV 169 (must be matched against the actual ACPI interrupt resource).
- DTB lists UFS clock references and resets `unipro_rst`, `crypto_rst`, `hci_rst`.
- Supplies listed: `vcc`, `vccq`, `vccq2`.
- No DTB `iommus`, `dma-coherent`, `phys`, or explicit `id` property was found in the prior audit. This does not prove that the Windows DMA path is identity-mapped.

## Porting sequence

### Phase 1 — source audit and strict platform contract
- Keep the upstream commit pinned.
- Add a Tank3 platform contract header.
- Reject absent or undersized ACPI resources; no hard-coded MMIO fallback.
- Keep writes, reset and DMA disabled until separately validated.

### Phase 2 — UEFI handoff
- Complete MT6895 UFS0 power-domain, AO/PDN clock and reset sequencing using verified DTB/kernel data.
- Leave the UFS link initialized and document exact register/descriptor ownership.
- Publish an ACPI device with MMIO and interrupt resources that match the actual platform.

### Phase 3 — read-only Storport bring-up
- Map only the ACPI-provided MMIO resource.
- Verify HCE/HCS only after UEFI handoff is established.
- Use one UTRL slot and one serialized request.
- Start with INQUIRY, TEST UNIT READY and READ CAPACITY(16); do not issue WRITE commands.
- Validate DMA mapping and cache coherency with a controlled memory test before enabling UFS transfers.

### Phase 4 — block I/O
- Confirm LU identity and logical block size.
- Add bounded READ(10/16) support and timeout/error recovery.
- Add WRITE only after explicit user-approved partition plan and verified write-protection policy.

## Acceptance criteria

A driver build is not a hardware validation. The first usable milestone requires:
- successful ARM64 WDK build;
- ACPI resource match without fallback;
- UEFI reports UFS link ready and relinquishes ring ownership;
- Storport maps the exact `0x2300` range;
- read-only INQUIRY and READ CAPACITY(16) succeed;
- no writes are issued and no GPT virtualization is enabled.

No bootable Windows image, functional Tank3 UFS driver, or successful hardware I/O is claimed at this stage.
