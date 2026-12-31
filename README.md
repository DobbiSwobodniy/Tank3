# Tank 3 Pro WoA development

The Windows-on-ARM64 work is tracked on branch tank3pro-woa-port.

- vendor/Mu-MediaTek — upstream MediaTek Project Mu / EDK2 ports.
- vendor/MediaTek-WOA-Drivers — upstream Windows ARM64 drivers.
- vendor/OBLUE-MT6895-Common — OBLUE MT6895 family device-tree/build reference.
- vendor/OBLUE-TANK3-Device — OBLUE Tank 3 product configuration reference.
- woa/PORTING_STATUS.md — current state and blockers.
- woa/UPSTREAM_AUDIT.md — audit of upstream MT6895 UFS implementations and OBLUE Tank 3 kernel references.
- woa/device/TANK_3/BOARD_NOTES.md — Tank 3 Pro Android 16 DTB-derived facts.
- woa/device/TANK_3/edk2/Tank3ProPkg — TANK_3-specific EDK2 package work.

The identity-DMA backend is default-disabled. Tank3UfsProbeDxe is a read-only UFSHCI diagnostic driver; it never submits a UFS command or starts DMA. No firmware image is approved for flashing.
