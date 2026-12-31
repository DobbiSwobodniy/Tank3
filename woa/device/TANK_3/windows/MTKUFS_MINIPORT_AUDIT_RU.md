# Windows 11 UFS Storport miniport audit — Tank 3 Pro

## Upstream source

The pinned `MediaTek-WOA-Drivers` submodule contains:
- `soc/mt6895/mtkufs/mtkufs.c`
- `soc/mt6895/mtkufs/mtkufs.inf`

The INF matches ACPI hardware ID `ACPI\\MTKU0001`. The source is an MT6895 reference miniport, not yet a validated Tank 3 Pro driver.

## Important hand-off requirement

The miniport's `MtkUfsInitialize()` checks that UFSHCI HCE is enabled and HCS.DevicePresent is set. If either is false, it returns FALSE. It does not power up the PHY, enable UFS0 RTFF MTCMOS, sequence the PMIC rails, or establish the UniPro link. Its comments explicitly assume that UEFI has already initialized the UFS link.

The current Tank3ProPkg UFS DXE entry point deliberately returns `EFI_UNSUPPORTED` and does not initialize the controller. Therefore the upstream Windows miniport cannot currently start on Tank 3 Pro. UEFI link bring-up is the prerequisite.

## Platform resource assumptions

The miniport's `MtkUfsFindAdapter()` uses the first Storport access range when present. If no valid range is supplied, it falls back to MMIO base `0x112B0000` and length `0x3000`.

Tank 3 Pro Android 16 DTB reports:
- MMIO base `0x112B0000`
- MMIO size `0x2300`
- GIC SPI 137 / GSIV 169, level-high
- ACPI HID required by the INF: `MTKU0001`

The platform ACPI table must supply the exact `0x2300` resource and GSIV 169. Do not rely on the miniport's `0x3000` fallback; that exceeds the DTB-described window.

A non-production ASL resource template is in `acpi/SSDT-UFS0.asl.template`. It has not been compiled with iasl or integrated into a firmware image.

## DMA and queue assumptions to fix before enabling

The reference miniport:
- allocates a fixed 32-entry UTRL array and a task-management ring inside a Storport uncached extension;
- aligns the region to 1024 bytes;
- obtains a base with `StorPortGetPhysicalAddress()` and writes its low/high halves to UTRLBA/UTRLBAU and UTMRLBA/UTMRLBAU;
- advertises both 32-bit DMA and full 64-bit DMA capability;
- does not visibly gate 64-bit ring addresses on UFSHCI CAP.64AS;
- stops old rings with a fixed 100-us stall rather than polling UTRLRDY/UTMRLRDY to the required state;
- maps SGL physical addresses with `MmMapIoSpace()` to access bounce-buffer data.

Tank 3 Pro has no UFS-node `iommus` or `dma-coherent` property, and the 64-GiB identity `dma-ranges` is only static DTB evidence. The actual Storport DMA address semantics, SMMU configuration and cache behavior must be verified. In particular, do not assume an SGL DMA address is also a CPU physical address that can safely be passed to `MmMapIoSpace()`.

Before the miniport is enabled:
1. Read CAP and validate NUTRS/NUTMRS and CAP.64AS.
2. Check the entire DMA ring address/range, alignment and address width.
3. Poll UTRLRDY/UTMRLRDY after stopping the UEFI rings; do not rely only on a fixed delay.
4. Confirm Storport SGL addresses and uncached-extension addresses are device-visible DMA addresses for this platform.
5. Query the actual UFS LUN descriptors, capacity and logical block size before using them.

## LUN and partition policy

The reference exposes one OS-visible LUN and maps it to physical UFS LU2, hiding LU0/LU1 (preloader and backup). This is a sensible starting point, but live LU descriptors and capacity must be checked.

The reference also overlays a virtual GPT, assumes 4096-byte GPT sectors, silently drops writes to GPT sectors and blocks writes outside an allowlist. That policy is device-specific and must be reviewed before using the driver for Windows installation or future partition management. It is not a generic Storport miniport behavior.

## Current status

The upstream miniport is pinned as a submodule reference. No Tank 3 Pro-specific Storport fork, WDK build, ACPI table integration or live UFS test has been completed. Keep it disabled until the UEFI UFS hand-off and DMA path are proven.
