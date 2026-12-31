# Android 16 prebuilt binary match — Tank 3 Pro

Reference repository: https://github.com/oblue-mediatek-dev/android_device_oblue_TANK3-kernels
Branch: uwu-17.0
Pinned commit: d13937b12012dd71c33a986c16116e8f6951445a

The repository is a prebuilt Android 16 kernel package. Its kernel-headers/Makefile reports Linux 6.12.81. The branch does not contain a full kernel source tree, .config, Module.symvers, vmlinux or kernel build scripts; it cannot be treated as the matching 6.12.81 source tree.

## Byte-for-byte matches

Git blob SHA-1 was calculated from the user's stock firmware files and compared with the corresponding Git blob SHA in the OBLUE branch.

| Stock firmware artifact | OBLUE path | Size | Git blob SHA-1 |
|---|---|---:|---|
| boot.img-kernel | Image.gz | 20,429,975 | 8e7b63cb169cba9ebc342bf30a17e51a459102c0 |
| DTB extracted from vendor_boot.img | dtbs/mt6895.dtb | 335,703 | 4b0ee19f612d7583f542286595133436148614de |
| dtbo.img | dtbo.img | 8,388,608 | 1db69e08a81722200cc4278a393402c4dcf3ee5c |
| modules.load | vendor_ramdisk.modules.load | 3,624 | e0feadf86faf760655e11a4748eda92f6135eb4f |
| modules.load.recovery | vendor_ramdisk.modules.load.recovery | 3,593 | 1747ebf76c6ddd43d55173975ed71ee142a24942 |

The following seven modules are also exact binary matches:

| Module | Git blob SHA-1 |
|---|---|
| clk-mt6895.ko | 1dd92e6443f6634f6979ee64a38dd6b9a73d40ce |
| mtk-scpsys-mt6895.ko | aa49549a230868428881936c550ce0d87e66c8c0 |
| mtk_iommu.ko | 12c09cbbb0c5f9d149eed9e04995348dc9988790 |
| mtk_iommu_util.ko | a6eb412c5a99050a7b05e430a5f2e01c33e65734 |
| phy-mtk-ufs.ko | bf1a2ee9b3aac746677f611eebf8e14edc3de495 |
| ufs-mediatek-dbg.ko | 845f8667a8f86a5a83a26bff0f24d04f8ae29b36 |
| ufs-mediatek-mod.ko | e1c010deba08c5077febaa8d98e9fb9b818c5d6e |

The OBLUE package contains 504 .ko files across its module sets. The user's vendor_boot module directory contains 214 modules; the seven listed above and the vendor-ramdisk load lists match exactly.

## Important unresolved vermagic discrepancy

The matching UFS module reports vermagic:
6.12.81-android16-6-gca5766f3795d-4k

The matching boot kernel release extracted from the stock image is:
6.12.81-android16-6-g9d97702e6839-ab15827451-4k

The strings differ even though the OBLUE kernel Image.gz and the user's boot.img-kernel are byte-for-byte identical, as are the selected modules. This discrepancy is present in the stock binary package itself. Do not infer module loadability from the hash match alone; it needs confirmation from a live device module-load log or exact kernel build configuration.

## How this is used

- Use the pinned submodule as the exact Android 16 binary reference for kernel image, DTB, DTBO and module behavior.
- Use its DTB and modules for static analysis and ABI cross-checks.
- Do not claim it supplies kernel source or a reproducible kernel build environment.
- Do not flash its Image.gz, DTB or DTBO as a new build; they are reference copies of the user's existing stock files.
