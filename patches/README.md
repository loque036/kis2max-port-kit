# Source patches

The ROM is current LineageOS cm-14.1 plus these patches, by project path. Apply them with
`device/zte/v815w/tools/apply-patches.sh` from the top of the tree after every `repo sync`
(already-applied patches are skipped).

## MediaTek changes from TestMT6572

[TestMT6572](https://github.com/TestMT6572) made LineageOS 14.1 run on MT6572 phones with the stock
KitKat kernel (Micromax A102). Their forks stopped in 2017-18 and are 6 to 262 commits behind
LineageOS, missing years of security fixes, and mixing them with current LineageOS broke the build
(the 2024 HID backport, `SQLiteTokenizer`). So the forks are not used; their MediaTek changes are:

| Project | Patches | From |
|---|---|---|
| frameworks/base | 0001 (squashed: graphics, hwui, MTP, camera, carrier name, KernelUidCpuTimeReader, NativeDaemonConnector, MediaPlayer JNI, BatteryStats) | fork diff vs LineageOS |
| frameworks/av | 0001 (squashed: MTK audio stubs, camera parameters, OMXCodec, color formats, dpframework headers) | fork diff vs LineageOS |
| frameworks/av | 0002 audioserver gets the nvram and system groups, so the stock audio HAL can read its calibration in /data/nvram | ours |
| frameworks/av | 0003 cameraserver gets the media/system groups and preloads libmtkjpeg, so the stock JPEG encoder does not bind to the platform libjpeg | ours |
| frameworks/av | 0004 CameraSource maps the MediaTek I420 video frame format (`yuv420i-yyuvyy-3plane`) and accepts the camera refusing an explicit YUV buffer mode, so video recording works | ours |
| frameworks/av | 0005 (8.1) CameraClient maps MediaTek's extended shutter and JPEG messages to the AOSP ones | ours |
| hardware/interfaces | 0005 (8.1) the camera provider gets the groups the KitKat media server had, for the stock camera HAL | ours |
| hardware/interfaces | 0006 (8.1) the sensors service gets the input group: the stock KitKat sensors HAL reads /dev/input | ours |
| hardware/lineage/interfaces | 0001 (8.1) preview buffers are real window buffers: the stock camera HAL takes a reference to the object around the handle | ours |
| packages/apps/Snap | 0002 (8.1) 640x480 video uses the 480p profile: 8.1 has no VGA quality | ours |
| system/core | 0012 (8.1) libsuspend tells the 3.4 kernel again when the screen is off (early suspend, code of 7.1): without it the display and the touch keys stayed on | ours |
| frameworks/base | 0001 (8.1) the brightness slider follows the automatic brightness | ours |
| packages/apps/Settings | 0001 (8.1) the same for the percentage in Settings | ours |
| frameworks/native | 0001 MediaTek: Fix Graphics | commit 9e109b3a |
| frameworks/opt/telephony | 0001-0004 (fake ICCID, 2G/3G switch, carrier name, USSD) | commits |
| system/core | 0001-0009 (battery voltage, MTK mkbootimg, permissive init, MTK serial, old-kernel fixes, log noise) | commits |
| external/wpa_supplicant_8, packages/apps/Dialer, packages/services/Telephony, system/netd | 0001 (squashed) | fork diff vs LineageOS |
| system/bt | 0001 skip the BLE offload features query (their "Fix bluetooth", a79814bf, redone on LineageOS) | |

Not carried: vendor/codeaurora/telephony's one change, which only strips LineageOS's IMS phone-id
lookup from QtiImsExtUtils (an older-API workaround; the Kis has no IMS).

system/core 0003 keeps only the init.cpp half: init is always permissive. It is needed: the Kis
bootloader (lk) passes its own kernel command line and ignores the boot image's, so
androidboot.selinux never arrives (build 23 dropped 0003 and booted enforcing). LineageOS already
has the service.cpp half as fb9270766. system/sepolicy is still their fork (0 commits behind), in the
local manifest.

Squashed patches come from `https://github.com/LineageOS/<repo>/compare/cm-14.1...TestMT6572:<repo>:cm-14.1.diff`;
the others from `git format-patch --cherry-pick --right-only los/cm-14.1...mtk/cm-14.1`.

## Features

| Project | Patch | From |
|---|---|---|
| frameworks/native | 0002 optional Back/Menu swap for the phone's own keys (`persist.sys.keys.swap_back_menu`) | ours |
| frameworks/base | 0002 long-press and double-tap actions for the hardware back key | ours |
| vendor/cmsdk | 0001 the two back key settings (hidden) | ours |
| packages/apps/CMParts | 0001 Settings > Buttons: back key actions and the "Swap back and menu buttons" switch | ours |
| packages/apps/Snap | 0001 a saved video quality without a camcorder profile is replaced by a supported one instead of crashing the camera | ours |
| system/core | 0010 battery current from the MediaTek charge current and fuel gauge estimate, with Android's sign | ours |
