# Guarded MT6895 identity-DMA backend

This module implements the same UFS_DMA_MAPPING_OPS callback contract used by the Tank3Pro v1.13 UFS DMA mapper.

- DTB evidence: identity /soc/dma-ranges aperture [0, 64 GiB); no explicit UFS iommus binding.
- Runtime SMMU/security state is not proven.
- PcdMtkUfsIdentityDmaVerified defaults to FALSE; callback acquisition and mapping both return EFI_UNSUPPORTED while disabled.
- If a platform build enables the PCD after runtime proof, the backend validates page alignment and the entire 64-GiB range, returns the identity address and tracks a token for unmap.
- It is not an SMMU driver. Cache maintenance remains separate and mandatory because the UFS node has no dma-coherent property.

The backend is not yet wired into the controller entry point. Keep UTRL doorbell and SCSI submission disabled until the real DMA and cache contract is proven.
