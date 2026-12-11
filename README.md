# kis2max port kit

<!-- badges: static shields.io images; the build badge is updated after every build -->
![LineageOS](https://img.shields.io/badge/LineageOS-14.1_(Android_7.1.2)-167C80)
![Build](https://img.shields.io/badge/build-passing_(build_25)-brightgreen)
![Last good build](https://img.shields.io/badge/last_good_build-2026--12--10-brightgreen)
![SELinux](https://img.shields.io/badge/SELinux-permissive-orange)
![License](https://img.shields.io/badge/license-Apache_2.0-blue)

Unofficial LineageOS builds for the **ZTE Kis II Max (V815W, P172R10)**: MediaTek MT6572, two
Cortex-A7 cores, Mali-400 GPU, 512 MB RAM, 4 GB eMMC. ZTE only ever shipped Android 4.4.2 for it.

The goal is **Android 8.1 Go**; LineageOS 14.1 (Android 7.1) on the stock 3.4 kernel is the first
step and the fallback.

This repository is the device tree for `device/zte/v815w` plus everything around it: the MediaTek
source patches, the build scripts and the tools. It does **not** contain ZTE's proprietary blobs or
any built images. The only binary is the stock ZTE kernel (`kernel`), as in the
[TWRP tree](https://github.com/loque036/android_device_zte_v815w-twrp).

> **Made by an AI.** The device tree changes, patches, scripts and docs in this repository were
> written by **Claude** (Anthropic's AI model, working through Claude Code): the debugging and
> root-cause analysis too, on a build server and over adb. [@loque036](https://github.com/loque036)
> owns the project and the phone. They decided what to work on, tested every build on the real
> device and reported what was broken. Commit messages explain the reasoning behind each fix.
> Review the code before you rely on it, as you would any other unofficial ROM.

## Status

| Version | Android | Boots | Notes |
|---|---|---|---|
| 14.1 | 7.1.2 | yes (build 25) | stock 3.4 kernel, SELinux permissive |
| 15.1 Go | 8.1 | planned | needs a kernel built from source: first one builds ([kernel-source](kernel-source/)), not boot-tested |

### What works on LineageOS 14.1

From the romtest app on build 14 (222 checks, run by hand on the phone) plus the fixes and checks
since, up to build 25. Numbers in brackets are [fixes](docs/FIXES.md).

| Area | ✅ Working | ❌ Not working | ❔ Not tested yet |
|---|---|---|---|
| **System** | Boot; Mali-400 GPU; 480x800 display, rotation, brightness; CPU scaling; thermal zones; battery saver; SELinux policy with domains for every MediaTek daemon (26) | SELinux still permissive (enforcing not tested again since fix 26); no hardware keystore | Doze |
| **Memory** | zram swap, 384 MB (23); 7 apps kept in the background (28) | | |
| **Touch & keys** | Touch (2 points); vibration; notification LED; Home/Back/Menu keys with long-press and double-tap actions, Back/Menu swap (24) | | |
| **Wi-Fi** | On/off, scan, connect, reconnect after sleep, Wi-Fi Direct | | Hotspot with a Wi-Fi 6 client (kernel fix 32 shipped in build 26) |
| **Bluetooth** | On/off, discovery, pairing, A2DP audio, AVRCP buttons | | Call audio (HFP), file transfer |
| **Audio** | Speaker, ringtones, notifications, alarms, microphone recording (15, 31), headphone jack | No echo cancellation effect for VoIP apps | Earpiece, headset mic/button |
| **Camera** | Photos at full size (16); video at 640x480 (the default), about 18 fps, software encoder (19) | No autofocus lock or face detection (stock HAL) | |
| **Location** | GPS tracks satellites again (18, 20, 29) | | A satellite fix outdoors; signal near a window was weak (one satellite at 16-19 dB-Hz) |
| **Telephony** | IMEI; one SIM slot (21); modem registers for emergency use | | SIM, calls, SMS, mobile data, USSD |
| **Storage & USB** | One internal storage volume (14); SD card; MTP, PTP, charging | | USB tethering |
| **Power** | Charging (also while off); no stuck wake locks (18); battery current while charging (27) | | Deep sleep and battery life on battery; battery current on battery |
| **Sensors** | Accelerometer, light, proximity; only real sensors declared (17) | | |
| **Other** | FM radio app: tunes, FM audio path on/off, volume keys (30) | FM recording (the stock audio HAL has no FM input); Widevine DRM; scheduled power on/off (not in LineageOS) | FM sound (by ear) |

### Planned

- **SELinux enforcing**: one supervised enforcing boot, then drop `system/core` 0003.
- **Kernel from source** ([kernel-source](kernel-source/)): boot test (cameras now included), the
  other three panels; then **Android 8.1 Go**.
- **Extras**: a Back short-press action; scheduled power on/off.

## Layout

| Path | What |
|---|---|
| `*.mk`, `rootdir/`, `configs/`, `overlay/`, `sepolicy/` | Device tree for `device/zte/v815w` (started from the Micromax A102 tree by the TestMT6572 project) |
| `kernel` | Stock ZTE 3.4.67 kernel (zImage) |
| `audio_shim/` | `audio.primary.mt6572`: loads the stock MediaTek audio HAL under the id Nougat expects (12) |
| `libmtk_symbols/` | Functions the KitKat blobs need that Nougat lacks, preloaded into every process (11) |
| `patches/` | MediaTek changes to LineageOS projects, applied by `tools/apply-patches.sh` ([README](patches/README.md)) |
| `manifest/kis2max.xml` | Local manifest (`.repo/local_manifests/`) |
| `proprietary-files.txt`, `tools/mkvendor.py` | Blob list and the script that makes `vendor/zte/v815w` from a stock system dump |
| `scripts/` | Build and sync scripts, Docker images |
| `docs/` | [CHANGELOG](docs/CHANGELOG.md), [FIXES](docs/FIXES.md) |

## Building (outline)

1. Sync: `repo init -u https://github.com/LineageOS/android.git -b cm-14.1`, copy
   `manifest/kis2max.xml` to `.repo/local_manifests/`, put this repo at `device/zte/v815w`, and run
   `scripts/sync.sh` in the image from `scripts/docker/Dockerfile.sync`.
2. Blobs: dump `/system` from the stock firmware and run `tools/mkvendor.py` to make `vendor/zte/v815w`.
3. Patches: `bash device/zte/v815w/tools/apply-patches.sh` from the top of the tree (again after every sync).
4. Build: `scripts/build.sh` in the image from `scripts/docker/Dockerfile` (Ubuntu 16.04, OpenJDK 8).
   The output is `out/target/product/v815w/lineage-14.1-*-UNOFFICIAL-v815w.zip`.
5. Install with TWRP from the TWRP tree above. Back up first.

## Credits

- [LineageOS](https://lineageos.org/).
- The [TestMT6572](https://github.com/TestMT6572) project and adi766: the MT6572 LineageOS 14.1 work,
  the Micromax A102 device tree and the MediaTek changes in `patches/`.

## License

Apache 2.0, see [LICENSE](LICENSE). The stock kernel and the patches keep their own licenses.
