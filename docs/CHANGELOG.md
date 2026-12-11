# Changelog

Builds flashed on the phone (ZTE Kis II Max, V815W), newest first. Numbers in brackets are fixes:
see [FIXES.md](FIXES.md). "Build N" is the build server's counter for LineageOS 14.1; builds 1 to 11
did not compile and are only covered by the fixes they led to.

Install from TWRP for this phone ([android_device_zte_v815w-twrp](https://github.com/loque036/android_device_zte_v815w-twrp)).
The zip writes boot and system only and never touches recovery. Back up first: TWRP backup of boot,
system and data (`/data/nvram` holds the IMEI and calibration).

## LineageOS 14.1 (Android 7.1.2)

### 2026-12-12, build 26 (fixes up to 32)

- GPS (29): the receiver tracks satellites again (none before). Tested outdoors: fix after
  68 s from a cold start, 39 s warm, about 8 m; up to 6 satellites, signal up to 40 dB-Hz.
  Near a window indoors only one weak satellite.
- FM radio (30): no longer crashes. Tested on build 26: tunes, the audio HAL turns its FM path
  on and off and follows the volume keys; the sound itself is not checked by ear yet. Recording
  FM is not possible and shows an error.
- Recorder (31): no crash when a recording wrote nothing. Recording tested.
- Wi-Fi (32): hotspot fix for Wi-Fi 6 clients in the stock kernel. Tested: boots, Wi-Fi
  works; a Wi-Fi 6 client joining the hotspot is not tested yet.
- Also includes build 25.

### 2026-12-10, build 25 (fixes up to 28)

- Power (27): battery current is reported. Tested on build 25 while charging (+213 mA, as the
  driver measures); the value on battery (fuel gauge estimate, negative) is not tested yet.
- Memory (28): 7 apps stay cached in the background instead of 5. Tested: no kernel low-memory
  kills while opening 12 apps in a row; zram held about 60 MB.
- Also includes build 24.

### 2026-12-10, build 24 (fixes up to 26)

- SELinux (26): the device policy is part of the build for the first time: labels for the
  MediaTek hardware, a domain for every MediaTek daemon, rules for Android's services. The phone
  still runs permissive. Tested on build 24: every MediaTek daemon in its own domain, labels
  applied, swap, Wi-Fi, no crashes.
- Memory (26): zram swap now comes from init (`swapon_all`), not a shell script.

### 2026-12-10, build 23 (not for use)

- Booted SELinux enforcing by accident (the bootloader ignores the boot image's
  `androidboot.selinux=permissive`), and surfaceflinger, the media servers and zygote
  crash-looped. Flashed back to build 21 within the hour; its log gave build 24's fixes.

### 2026-12-10, build 21 (fixes up to 24)

- Camera (19): the camera app records 640x480 by default (a `vga` camcorder profile, which is
  what Snap asks for). Tested on build 21: 640x480 file with sound, from a fresh camera app.
- Checked again on build 21: boot, zram 384 MB, AGPS helper, one SIM slot, no wake lock left
  90 s after the screen goes off (the radio one while the screen is on is Android's signal
  polling). Deep sleep on battery not measured yet.

### 2026-12-10, build 20 (fixes up to 24)

- Memory (23): zram swap is on again (384 MB). Tested on build 20.
- Camera (19): the camera app no longer crashes when its saved video quality has no profile
  any more (phones updated from older builds); Snap patch 0001. Not tested on the phone.
- Known issues: the camera app still records 176x144 by default (fixed in build 21).

### 2026-12-10, build 19 (fixes up to 24)

- Video (19): recording works and the files play: 640x480 at about 18 fps through the
  platform's software H.264 encoder (MediaTek's KitKat encoder cannot run in Nougat's media
  processes). Tested on build 19.
- Known issues: zram swap is off again (the size write was dropped; fixed in build 20). The
  camera app records 176x144 until 640x480 is chosen in its video settings (fixed in build 20).

### 2026-12-10, build 18 (fixes up to 24)

- GPS / power (18): the phone sleeps again; no more GnssLocationProvider wake lock held from boot.
  The same stuck system thread also kept new apps out of the launcher until it restarted and
  lost home screen widgets on reboot; both fixed. Tested on build 18 (GPS fix itself untested
  indoors).
- GPS (20): the AGPS helper starts and stays up.
- Telephony (21): one SIM slot, as the phone has; no phantom slot 2 without IMEI.
- Display (22): translucent status bar on the home screen.
- Memory (23): zram swap is on.
- Buttons (24): Settings > Buttons > Back: long-press and double-tap actions, and "Swap back and
  menu buttons". Tested with real key events: short press, long press, double tap, swap.
- Known issues: video recording starts but hangs on stop and leaves an unplayable file (fixed in
  build 19). After updating, the camera may need its settings reset once if it had 1080p video
  selected (Settings > Apps > Camera > Storage > Clear data).

### 2026-12-09, build 17 (fixes up to 17)

- Camera (16): photos are saved (full size, 1728x2880); reopening the camera after going home
  works. Tested on build 17. Video recording not tested yet.
- Features (17): USB host declared; no more fake gyroscope, front camera or 5-finger touch.
  USB OTG devices still get no power (under investigation).
- Known issues: same as build 16, minus the camera.

### 2026-12-09, build 16 (fixes up to 15)

- Storage (14): one internal storage volume instead of three; screenshots, camera saves and app
  exports work again. Tested on build 16.
- Audio (15): no more audioserver crash loop, so no speaker pops from it; microphone recording
  works and the audio driver reads its calibration. Tested on build 16 (recording and playback
  without a crash; sound quality not judged yet).
- Known issues: taking a photo crashes the camera service (the MediaTek display client gets a
  preview buffer it measures as 0 bytes); the GPS side holds a wake lock, so the phone never deep
  sleeps; the Wi-Fi hotspot crashes the stock kernel when a Wi-Fi 6 device joins (patched kernel
  ready, not flashed yet); AGPS and Widevine do not load; SELinux permissive.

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
