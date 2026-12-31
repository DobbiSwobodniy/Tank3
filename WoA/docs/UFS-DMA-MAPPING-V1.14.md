# Tank3ProWoA UFS DMA mapping — v1.14 checkpoint

Date: 2027-01-01

## Source package

- User source base: `Tank3ProWoA_source_v1.13.zip` from the persistent Library.
- Updated source package: `Tank3ProWoA_source_v1.14.zip`
- Library location: `/Projects/Tank3ProWoA/releases/Tank3ProWoA_source_v1.14.zip`
- SHA-256: `62bd17b3144be14abe6b306f69d1033e7d98cdcf27942bc5c3f64d1d4fa4b440`

## v1.14 changes

The DMA mapping layer now validates the allocation object before calling a platform mapper:
- nonzero allocation metadata and `Size <= AllocationSize`;
- exact `Pages * 4096` page-rounded length, with overflow protection;
- page alignment and Host-pointer/EFI-allocation consistency;
- overflow-safe full allocation range checks against the candidate 64-GiB aperture;
- rejection of stale or partially active mapping state.

If a mapper returns an out-of-aperture device address and cleanup fails, the mapping token, context and Unmap callback are retained so cleanup can be retried. The invalid device address is never marked valid. Freeing a buffer is rejected while any mapping state remains active.

## Verification performed

On the v1.14 source tree:
- all prior static audits passed;
- new DMA buffer invariant audit: 12/12;
- EDK2 package fail-closed audit: 10/10;
- UCD/UTRD/PRDT host tests passed;
- DMA Map/Unmap host tests passed, including failed-Unmap cleanup retry;
- Clang AARCH64 object compilation passed for DMA descriptor and mapping code.

These are source audits, host tests and AARCH64 object checks. They are **not** a complete EDK2 firmware build, WDK driver build, or physical-device test.

## Hardware safety state

The MT6895 platform Map/Unmap backend is still absent. The DTB-derived 64-GiB aperture is only a range constraint; it does not prove runtime identity DMA, SMMU bypass, secure-world configuration, or cache coherency. UTRL doorbell, SCSI submission, DMA bus mastering and storage writes remain disabled.

The separate GitHub Actions run #20 also passed the main-repository fail-closed policy audit: [run #20](https://github.com/DobbiSwobodniy/Tank3/actions/runs/53042874272). That build still compiles the GCD-only ARM64 probe; it does not build the v1.14 package or enumerate UFS.
