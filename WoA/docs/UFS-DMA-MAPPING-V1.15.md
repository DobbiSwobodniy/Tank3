# Tank3ProWoA UFS — v1.15 EDKII IOMMU backend checkpoint

Date: 2027-01-01

## Source package

- Library archive: `Tank3ProWoA_source_v1.15.zip`
- Library file ID: `file_000000003c609210b86e4d6fa470cec5`
- SHA-256: `04f34d8840cd479c57d02cd0865bb0679c5e12fb66041bdba9d7051b17c31d22`

## New implementation

Added `MtkUfsIommuBackend.c/.h` as a generic adapter for EDKII `EDKII_IOMMU_PROTOCOL`:
- requires an explicit protocol instance and UFS device handle; there is no CPU-physical identity fallback;
- UFS-to-RAM DMA uses BusMasterWrite and IOMMU_ACCESS_WRITE;
- RAM-to-UFS DMA uses BusMasterRead and IOMMU_ACCESS_READ;
- applies per-device access with `SetAttribute`;
- revokes device access before `Unmap`;
- retains mapping tokens across failed permission revoke or Unmap so cleanup can be retried;
- blocks backend unbind while mappings remain active.

## Verification

- 123 PASS results across the v1.15 static audit and test run;
- IOMMU backend audit: 15/15;
- host tests cover direction, access permissions, partial-map cleanup, failed Map with a token, SetAttribute failure and retry, and Unmap failure and retry;
- Clang produced three freestanding AArch64 ELF relocatable objects: DMA descriptors, DMA mapping layer, and IOMMU backend.

## Not yet integrated or proven on Tank 3 Pro

The generic backend is not bound to a real UFS device. ACPI UFS remains disabled (`_STA=0`), so there is no UFS DeviceHandle to pass to Bind. The Android 16 DTB does not prove that the UFS stream ID is attached to the correct SMMU domain or that secure firmware permits this DMA path.

No full EDK2 package build, WDK .sys build, UFS enumeration, block I/O, or hardware test is claimed. UFS command submission and DMA bus mastering remain disabled until the Tank3 UFS handle, SMMU stream/domain, cache coherency and LK/ATF handoff are verified.
