# Fixes

Every fix that made LineageOS 14.1 build or run on the ZTE Kis II Max, numbered in the order they
were made. The changelog refers to these numbers. Each one is a commit; the commit message has the
reasoning.

| # | Area | What and why | Commit |
|---|---|---|---|
| 1 | Build | The A102 reference tree inside the source tree defined `libbt-vendor` a second time. It now lives outside the tree and out of the manifest. | (server layout) |
| 2 | Build | KitKat copies of framework libraries (`libaudioflinger`, `libaudio-resampler`, `libOpenMAXAL`, `libreference-ril`, generic keystore/local_time/power HALs) overrode the Nougat ones. They are left out of `proprietary-files.txt`. `libdpframework` becomes a prebuilt module, because MediaTek code includes its headers. | a75b1d8 |
| 3 | Build | Jack, the Android 7 Java compiler, talks TLS 1.0/1.1 to its local server, which current OpenJDK 8 disables. Re-enabled inside the build image only. | scripts/docker/Dockerfile |
| 4 | Build | Jack needs `$USER`, which a container does not set. | scripts/docker/Dockerfile |
| 5 | Build | Bluetooth: the TestMT6572 `system/bt` fork predates LineageOS's 2024 HID security backport, and the two no longer fit together. `system/bt` is now LineageOS plus the one MediaTek change (skip the BLE offload query). | 6e3d080 |
| 6 | Build | The WebView prebuilt is a Git LFS object; `repo sync` only fetched the pointer. The sync script pulls it, for arm only. | scripts/sync.sh |
| 7 | Build | The in-tree recovery came out at 8.4 MB, over the 6 MB partition. It is still built, because the OTA tools need its fstab, but without the size check. It is never flashed: TWRP stays. | b7d0fbb |
| 8 | Build | The TestMT6572 forks of 11 core projects were 6 to 262 commits behind LineageOS 14.1 (years of security fixes). Their MediaTek changes are now 21 patches in `patches/` on top of current LineageOS. Only `system/sepolicy` still comes from the fork. | df30391 |
| 9 | Build | Dropped the codeaurora telephony patch. It only removed Wi-Fi and LTE calling (IMS) code, which this phone does not have, and no longer applied. | 7fc9ee3 |
| 10 | Build | `tools/apply-patches.sh` records each patch as a commit with a marker, so running it twice is safe. | 1d63d69 |
| 11 | Boot | Stuck on the ZTE logo: the stock `libdpframework.so` needs three pmem functions from MediaTek's KitKat `libcutils`. Without them the Mali GPU driver, surfaceflinger, the media servers and zygote fail to load. `libmtk_symbols` now provides them. This kernel has no pmem device, so they fail exactly like the stock ones do here. | 48f6124 |
| 12 | Audio | No sound: the stock MediaTek audio HAL registers as module id `libaudio` (what MediaTek's KitKat framework asked for), but Nougat loads `audio` and rejects it. The new `audio.primary.mt6572` has the right id and hands everything to the stock HAL. | 1ea132e |
| 13 | Audio | audioserver could not read the HAL's calibration (volumes, speech tuning, DC offset) in `/data/nvram`, so it used defaults. It now has the `nvram` and `system` groups (`patches/frameworks/av/0002`). | b19b140 |
| 14 | Storage | Settings showed three "sdcard0" volumes, two of them damaged, and screenshots, camera saves and app exports failed with "no space" or "permission denied". vold matches the fstab pattern with fnmatch, where `*` also crosses `/`, so `mmc0*` matched the eMMC boot areas (mmcblk0boot0/1) too, and vold made one of those primary storage. The pattern now ends at `block/mmcblk0`. | 65de3c7 |
| 15 | Audio | audioserver crashed every ~11 s in bursts: speaker pops, recordings never finished. MediaTek's speech enhancement library checks in with `drvbd`, which was never started (no service, no `/dev/devmap`); after a 10 s timeout the library crashes the process on purpose. drvbd now starts as in stock. `nvram_daemon` also ran as root and `/data/nvram` lost its nvram group, so the audio calibration files could not be created; both now match stock. | c43ffb9 |
| 16 | Camera | Taking a photo killed the camera service. The stock JPEG encoder (libJpgEncPipe) is built against MediaTek's libmtkjpeg, but cameraserver already loads the platform libjpeg through libcameraservice, so the jpeg_* calls went there, failed libjpeg's struct size check, and libjpeg's error handler called exit() mid-capture. cameraserver now preloads libmtkjpeg and has the groups the KitKat media server had (`patches/frameworks/av/0003`). | d56cd2e |
| 17 | Features | USB host is declared, as in stock. The gyroscope, front camera and 5-finger touch declarations are gone (the phone has one back camera, an accelerometer, light and proximity sensors and 2 touch points). The compass stays declared by Android's standard handheld_core_hardware.xml. | d56cd2e |
