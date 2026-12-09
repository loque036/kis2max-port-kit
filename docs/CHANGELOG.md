# Changelog

Builds flashed on the phone (ZTE Kis II Max, V815W), newest first. Numbers in brackets are fixes:
see [FIXES.md](FIXES.md). "Build N" is the build server's counter for LineageOS 14.1; builds 1 to 11
did not compile and are only covered by the fixes they led to.

Install from TWRP for this phone ([android_device_zte_v815w-twrp](https://github.com/loque036/android_device_zte_v815w-twrp)).
The zip writes boot and system only and never touches recovery. Back up first: TWRP backup of boot,
system and data (`/data/nvram` holds the IMEI and calibration).

## LineageOS 14.1 (Android 7.1.2)

### 2026-12-09, build 14 (fixes up to 13)

- First build that boots to Android: setup wizard, Wi-Fi scanning, camera module, sensors and the
  mobile radio service come up. IMEI intact after a data wipe.
- Boot (11): no longer stuck on the ZTE logo.
- Audio (12, 13): the main speaker output opens with the stock MediaTek audio HAL and its calibration.
- Hands-on tests (touch, sound, Bluetooth, calls) pending.
- Known issues: the AGPS helper (`mtk_agpsd`) and the Widevine L3 libraries need old OpenSSL
  functions and do not load (GPS itself should work, with slower fixes); about 10 MB of RAM free
  after boot and no swap yet.

### 2026-12-09, build 12 (fixes up to 10)

- First build that compiled on current LineageOS 14.1 plus the MediaTek patches (8). Flashed, but
  hung on the ZTE logo: the GPU driver could not load (fixed in 11).
