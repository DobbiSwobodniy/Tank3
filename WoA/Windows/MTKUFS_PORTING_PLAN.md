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
- Tank3 kernel DTS interrupt: `GIC_SPI 137`, level-high; translated GIC INTID / ACPI GSIV candidate is `169` (still cross-check target ACPI GIC tables).
- Clock providers: UFS AO config at `0x112B8000` and UFS PDN config at `0x112BC000`; clock IDs are in the pinned MT6895 binding header.
- Power domain: `MT6895_POWER_DOMAIN_UFS0_SHUTDOWN` (binding ID 2).
- Reset names: `unipro_rst`, `crypto_rst`, `hci_rst`; provider bit descriptions are recorded in `WoA/EDK2/TANK3_MT6895_UFS_DTS_AUDIT.md`.
- Supplies listed: `vcc`, `vccq`, `vccq2`.
- Exact Android 16 binary DTB has no UFS-node `iommus`, `dma-coherent`, `phys`, or explicit `id` property. This does not prove identity DMA; SMMU and secure-world mappings remain unresolved.
- Exact Android 16 binary DTB has `mediatek,ufs-rtff-mtcmos` and `mediatek,ufs-disable-mcq`, but no standard `power-domains` property. RTFF MTCMOS is handled through a secure-firmware interface in the vendor stack; do not substitute direct SCPSYS writes.
- MCQ is disabled by the Android 16 DTB. The Windows miniport must stay on legacy UTP transfer lists.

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

## Implementation update — 2026-12-31

A local MT6895 source port now exists at `WoA/Windows/MediaTekWOA/`.
It includes the pinned upstream Storport source, the required WDM ABI header,
a development INF, and a fail-closed Tank3 adaptation.

The current local source:
- validates the exact ACPI MMIO base and minimum resource length;
- removes the hard-coded MMIO fallback;
- maps but does not read the UFSHCI register range during FindAdapter;
- does not allocate or program DMA rings;
- keeps controller handoff disabled at compile time;
- refuses all SCSI requests while handoff is disabled;
- includes a read-only SCSI command whitelist for the future enabled path;
- refuses controller reset until Tank3-specific sequencing is implemented.

ARM64 COFF compile check passed in GitHub Actions run:
https://github.com/DobbiSwobodniy/Tank3/actions/runs/53036913139

Artifact is a 3,276-byte `.obj`, not a linked or signed `.sys`.

A separate audit found the MediaTek-WOA Mu-MediaTek MT6895 UEFI DXE and UFS
Pass Thru implementation. It is now the selected UEFI reference architecture,
but its pearl-board assumptions (SMC reset service, REFCLK, UniPro sequencing,
identity DMA/no-IOMMU) remain unverified for Tank 3 Pro. See
`WoA/EDK2/MT6895_UPSTREAM_UFS_DXE_AUDIT.md`.


## Tank3-specific DTS evidence added (2027-01-01)

The exact Tank3 kernel source has now been located and pinned:
- Repository: `8849-TANK3-Development/android_kernel_oblue_mt6895`
- Commit: `7c10c226b39e45b7fb1d81e9552037caaa999e99`
- DTS: `arch/arm64/boot/dts/oblue/mediatek/mt6895.dts`

The UFS node confirms the controller resource and adds board-specific interrupt, clock-provider, reset-provider and UFS0 shutdown-domain information. See:
- `WoA/EDK2/TANK3_MT6895_UFS_DTS_AUDIT.md`
- `WoA/EDK2/TANK3_ANDROID_DTB_SOURCE_DISCOVERY.md`
- `WoA/EDK2/MT6895_UFS_UPSTREAM_PIN_AND_TANK3_PORT_AUDIT.md`

The Android 16 binary DTB still needs a direct property-level comparison against this pinned source. The DTB evidence does not yet prove retained clock/power state at ExitBootServices or DMA/SMMU safety. Hardware access remains disabled.


The exact Android 16 `vendor_boot.img` DTB has now been extracted from the Library and parsed. Full evidence and SHA-256 are in `WoA/EDK2/TANK3_ANDROID16_UFS_BINARY_DTB_AUDIT.md`. This supersedes any assumption that the pinned LineageOS DTS power-domain property is present in the Android 16 binary.
