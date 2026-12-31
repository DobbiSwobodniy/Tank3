# Stage 16 — UTRL uses only a validated device-visible DMA address

The previous `UfsConfigureUtrl()` wrote `Utrl.Base` to UTRLBA/UTRLBAU. `Base` is the EFI page-allocation address; it is not proof of the bus address seen by MT6895 UFS.

The function now requires:
- `Utrl.Mapped == TRUE`
- `Utrl.DeviceAddressValid == TRUE`
- nonzero, 1024-byte-aligned `Utrl.DeviceAddress`
- CAP.64AS support when the device address exceeds 4 GiB

UTRLBA/UTRLBAU are programmed from `Utrl.DeviceAddress`, never from `Utrl.Base`.

No MT6895 Map/Unmap backend exists yet. The driver entry point remains inert, SCSI submission returns `EFI_UNSUPPORTED`, and UTRL doorbell submission is not implemented. This is a fail-closed correctness fix, not working UFS initialization.
