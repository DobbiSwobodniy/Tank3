# Guarded MT6895 identity-DMA backend

This module implements the same UFS_DMA_MAPPING_OPS callback contract used by the Tank3Pro v1.13 UFS DMA mapper.

- DTB evidence: identity /soc/dma-ranges aperture [0, 64 GiB); no explicit UFS iommus binding.
- Runtime SMMU/security state is not proven.
- PcdMtkUfsIdentityDmaVerified defaults to FALSE; callback acquisition and mapping both return EFI_UNSUPPORTED while disabled.
- If a platform build enables the PCD after runtime proof, the backend validates page alignment and the entire 64-GiB range, returns the identity address and tracks a token for unmap.
- It is not an SMMU driver. Cache maintenance remains separate and mandatory because the UFS node has no dma-coherent property.

## Integration

1. Add MtkUfsDmaIdentityBackendLib to the platform DSC and map it to this INF.
2. Keep PcdMtkUfsIdentityDmaVerified=FALSE in the DSC.
3. In the UFS host-controller platform layer, call UfsDmaGetIdentityMappingOps() and pass the returned callbacks to UfsDmaMapBuffer().
4. Keep UTRL doorbell and SCSI submission disabled until runtime DMA translation and cache behavior are proven.
