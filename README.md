# Tank 3 Pro WoA development

Branch: tank3pro-woa-port.

The active device-specific baseline is the user-provided Tank3ProWoA_source_v1.13.zip (SHA-256 c4a934cdaabce1c9fa3b7eb2c6b25f9b380b23c00f7c2636de352b03645c40e1). Its EDK2 package, UFS DMA/descriptor sources, diagnostics and host tests are maintained directly in this repository under woa/device/TANK_3 and tools.

Upstream references pinned as Git submodules:
- vendor/Mu-MediaTek — MediaTek Project Mu / EDK2.
- vendor/MediaTek-WOA-Drivers — MediaTek Windows ARM64 drivers.
- vendor/OBLUE-MT6895-Common — OBLUE MT6895 common device-tree/build reference.
- vendor/OBLUE-TANK3-Device — OBLUE Tank 3 product configuration reference.
- vendor/OBLUE-TANK3-A16-Kernel-Prebuilt — exact binary match for the user's Android 16 boot kernel, DTB, DTBO and selected vendor_boot modules; this is a prebuilt package, not full kernel source.

The binary match is documented in woa/device/TANK_3/docs/ANDROID16_PREBUILT_MATCH.md. The stock Android 16 UFS module/DTB audit is in woa/device/TANK_3/docs/UFS_ANDROID16_KERNEL_DRIVER_AUDIT_RU.md. The pinned Windows Storport reference is audited in woa/device/TANK_3/windows/MTKUFS_MINIPORT_AUDIT_RU.md; a non-production ACPI resource template is in woa/device/TANK_3/acpi/SSDT-UFS0.asl.template.

MtkUfsSipLib models the Android 16 MT6895 SMC64 ABI, including command/result registers. PcdMtkUfsAllowSipCalls=FALSE; no secure call is issued. See woa/device/TANK_3/docs/UFS_SIP_ABI_ANDROID16_RU.md.

The UFS Query READ_DESC builder/response validator and Device/Unit/Geometry descriptor parser are present with synthetic tests; they are not yet connected to hardware submission.

Current implementation is still bring-up scaffolding, not a bootable Windows package:
- UFS host-controller MMIO PCDs default to zero.
- UFS0 PDN probe and UIC command execution are gated off.
- AO clock writes and SMC calls are gated off.
- UFS DXE entry point does not claim or initialize the controller.
- SCSI submission returns EFI_UNSUPPORTED.
- No MT6895 DMA mapping backend exists; do not convert EFI physical addresses into DMA addresses by assumption.
- The Storport miniport cannot start until UEFI leaves HCE enabled and the UFS link active.

Run sh tools/run_all_checks.sh for host tests, AArch64 object compilation and the DMA address-safety audit. This is not a full EDK2 platform build or a hardware test.
