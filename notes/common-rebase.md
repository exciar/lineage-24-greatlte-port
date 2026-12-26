# Common-tree rebase: qcom-toolbox dreamlte A17 patches onto Codeberg universal8895-common lineage-23.2

| Patch | Result | Why |
|---|---|---|
| 0001 camera_headers | applied | |
| 0002 drop vendor/lineage device_framework_matrix | skipped | Codeberg already uses hardware/samsung/vintf/samsung_framework_compatibility_matrix.xml, which exists on 24.0 |
| 0003 usage_64bit bool | already in tree | |
| 0004 drop removed modules | hand-ported | schedulerservice is a prebuilt .so here; only configstore + power namespace |
| 0005 carry dtbhtool + mkbootimg.mk | hand-ported | dtbhtool already in Codeberg; took mkbootimg.mk, BOARD_CUSTOM_BOOTIMG_MK, mkdtbhbootimg |
| 0007 dtbhtool platform DTBH values | skipped | Codeberg's dtbhtool/samsung_dtbh.h already has the 8895 values (0x50a6 / 0x217584da) |
| 0006 drop eden_runtime hwservice | applied | |
| 0008 kernel toolchain | hand-ported | ARM GCC 15.2 (CakesTwix's) instead of GCC 4.9; same KERNEL_CC / KERNEL_CROSS_COMPILE / empty KERNEL_CLANG_TRIPLE approach. CONFIG_COMPAT_VDSO is off, so no ARM32 compiler |
| 0009 stop overriding HOSTCFLAGS | hand-ported | |
| 0010 drop /dev/sec-nfc label | already in tree | |
| 0011 dtbimg.h include | applied | |
| 0012 ramdisk XZ | skipped | already set in Codeberg (the fuzzed apply duplicated it, so the commit was dropped) |
| 0013 VINTF target FCM 7 | applied | |
| 0014 cgroups blkio/schedtune | applied | |
| 0015 legacy kernel eBPF | applied | |
| 0016 legacy gralloc mapper | hand-ported | |
| 0019 TEE daemon mcRegistry | applied with fuzz | |
| 0021 don't disable Codec2 | applied | |
| 0022 LOCALVERSION= | hand-ported | |
| 0023 legacy libion | hand-ported | |
| 0024 Pixel power HAL hint | applied | |
| 0025 AIDL thermal HAL | applied | |
| 0017 tmpfs /metadata | hand-ported | |
| 0018 mixer_gains + schedulerservice | skipped | greatlte ships its own mixer_gains.xml (device.mk); schedulerservice is a prebuilt .so in the common tree |
| 0020 Samsung AIDL vibrator | partly | the package is already used; only the missing hal_vibrator_default_exec label is added |
