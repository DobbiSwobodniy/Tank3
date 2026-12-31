[Defines]
  PLATFORM_NAME                  = Tank3Pro
  PLATFORM_GUID                  = A8F28D75-6A7D-47A4-9D33-6895A16B0001
  PLATFORM_VERSION               = 1.10
  DSC_SPECIFICATION              = 0x0001001B
  OUTPUT_DIRECTORY               = Build/Tank3Pro
  SUPPORTED_ARCHITECTURES        = AARCH64
  BUILD_TARGETS                  = DEBUG|RELEASE
[Packages]
  MdePkg/MdePkg.dec
  MdeModulePkg/MdeModulePkg.dec
  ArmPkg/ArmPkg.dec
  Tank3ProPkg/Tank3ProPkg.dec
[LibraryClasses]
  UefiDriverEntryPoint|MdePkg/Library/UefiDriverEntryPoint/UefiDriverEntryPoint.inf
  UefiLib|MdePkg/Library/UefiLib/UefiLib.inf
  DebugLib|MdePkg/Library/BaseDebugLibNull/BaseDebugLibNull.inf
  BaseLib|MdePkg/Library/BaseLib/BaseLib.inf
  BaseMemoryLib|MdePkg/Library/BaseMemoryLib/BaseMemoryLib.inf
  MmioLib|MdePkg/Library/BaseMmioLib/BaseMmioLib.inf
  UefiBootServicesTableLib|MdePkg/Library/UefiBootServicesTableLib/UefiBootServicesTableLib.inf
  MemoryAllocationLib|MdePkg/Library/UefiMemoryAllocationLib/UefiMemoryAllocationLib.inf
  PcdLib|MdePkg/Library/DxePcdLib/DxePcdLib.inf
  ArmSmcLib|MdePkg/Library/ArmSmcLib/ArmSmcLib.inf
  MtkUfsSipLib|Tank3ProPkg/Library/MtkUfsSipLib/MtkUfsSipLib.inf
[LibraryClasses.AARCH64]
  IoLib|MdePkg/Library/BaseIoLibIntrinsic/BaseIoLibIntrinsic.inf
  TimerLib|ArmPkg/Library/ArmArchTimerLib/ArmArchTimerLib.inf
  CacheMaintenanceLib|ArmPkg/Library/ArmCacheMaintenanceLib/ArmCacheMaintenanceLib.inf
[Components]
  Tank3ProPkg/Drivers/MtkUfsProbeDxe/MtkUfsProbeDxe.inf
  Tank3ProPkg/Drivers/MtkUfsAoClockDxe/MtkUfsAoClockDxe.inf
  Tank3ProPkg/Drivers/MtkUfsPdnProbeDxe/MtkUfsPdnProbeDxe.inf
  Tank3ProPkg/Drivers/MtkUfsTopologyAuditDxe/MtkUfsTopologyAuditDxe.inf
  Tank3ProPkg/Drivers/MtkUfsUicDxe/MtkUfsUicDxe.inf
  Tank3ProPkg/Drivers/MtkUfsDxe/MtkUfsDxe.inf
[PcdsFixedAtBuild]
  gTank3ProPkgTokenSpaceGuid.PcdMtkUfsHcBase|0x0
  gTank3ProPkgTokenSpaceGuid.PcdMtkUfsHcSize|0x0
  gTank3ProPkgTokenSpaceGuid.PcdMtkUfsAoCfgBase|0x112B8000
  gTank3ProPkgTokenSpaceGuid.PcdMtkUfsEnableAoClocks|FALSE
  gTank3ProPkgTokenSpaceGuid.PcdMtkUfsPdnCfgBase|0x112BC000
  gTank3ProPkgTokenSpaceGuid.PcdMtkUfs0PowerDomainOn|FALSE
  gTank3ProPkgTokenSpaceGuid.PcdMtkUfsAllowUicCommands|FALSE
  gTank3ProPkgTokenSpaceGuid.PcdMtkUfsAllowSipCalls|FALSE
