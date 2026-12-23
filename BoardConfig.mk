# inherit from the proprietary version
-include vendor/zte/v815w/BoardConfigVendor.mk

LOCAL_PATH := device/zte/v815w

# Off NINJA
#USE_NINJA := false

# Board
TARGET_BOARD_PLATFORM := mt6572
TARGET_CPU_ABI := armeabi-v7a
TARGET_CPU_ABI2 := armeabi
ARCH_ARM_HAVE_VFP := true
TARGET_CPU_SMP := true
TARGET_ARCH := arm
ARCH_ARM_HAVE_NEON := true
TARGET_NO_BOOTLOADER := true
TARGET_ARCH_VARIANT := armv7-a-neon
TARGET_ARCH_VARIANT_CPU := cortex-a7
TARGET_CPU_VARIANT:= cortex-a7
TARGET_CPU_MEMCPY_OPT_DISABLE := true
#WITH_SU := true

# Enable dex-preoptimization
WITH_DEXPREOPT := false
DONT_DEXPREOPT_PREBUILTS := true

# MTK KitKat blob shims. 8.1 no longer applies TARGET_LDPRELOAD (and LD_PRELOAD is dropped for
# AT_SECURE services), so the linker loads each shim next to the blob that needs it.
# Generated from the undefined symbols of the built system that libxlog/libmtk_symbols provide.
# libmtkjpeg: the stock camera libraries need MediaTek's libjpeg build. With the platform libjpeg
# jpeg_CreateCompress fails its struct size check and libjpeg calls exit() while taking a photo.
TARGET_LD_SHIM_LIBS := \
    /system/lib/hw/camera.default.so|libmtk_camera.so \
    /system/lib/libcam.camadapter.so|libmtk_camera.so \
    /system/lib/libcam.client.so|libmtk_camera.so \
    /system/lib/libcam.device1.so|libmtk_camera.so \
    /system/lib/libcam.paramsmgr.so|libmtk_camera.so \
    /system/lib/libcam.utils.so|libmtk_camera.so \
    /system/lib/libcam.camadapter.so|libmtkjpeg.so \
    /system/lib/libcam.camshot.so|libmtkjpeg.so \
    /system/bin/emcsmdlogger|libxlog.so \
    /system/bin/mtk_agpsd|libmtk_symbols.so \
    /system/bin/mtk_agpsd|libxlog.so \
    /system/bin/sn|libxlog.so \
    /system/bin/thermald|libxlog.so \
    /system/bin/thermal|libxlog.so \
    /system/lib/egl/libEGL_mali.so|libxlog.so \
    /system/lib/egl/libGLESv1_CM_mali.so|libxlog.so \
    /system/lib/egl/libGLESv2_mali.so|libxlog.so \
    /system/lib/hw/camera.default.so|libxlog.so \
    /system/lib/hw/gps.default.so|libxlog.so \
    /system/lib/hw/gralloc.mt6572.so|libxlog.so \
    /system/lib/hw/hwcomposer.mt6572.so|libxlog.so \
    /system/lib/kk-openssl/libssl.so|libmtk_symbols.so \
    /system/lib/libAGifEncoder.so|libxlog.so \
    /system/lib/liba3m.so|libxlog.so \
    /system/lib/libcorkscrew.so|libxlog.so \
    /system/lib/libdpframework.so|libmtk_symbols.so \
    /system/lib/libdpframework.so|libxlog.so \
    /system/lib/libja3m.so|libxlog.so \
    /system/lib/libaudio.primary.default.so|libxlog.so \
    /system/lib/libbwc.so|libxlog.so \
    /system/lib/libcamalgo.so|libxlog.so \
    /system/lib/libcam.camadapter.so|libxlog.so \
    /system/lib/libcam.campipe.so|libxlog.so \
    /system/lib/libcam.camshot.so|libxlog.so \
    /system/lib/libcam.client.so|libmtk_symbols.so \
    /system/lib/libcam.client.so|libxlog.so \
    /system/lib/libcam.device1.so|libxlog.so \
    /system/lib/libcamdrv.so|libxlog.so \
    /system/lib/libcameracustom.so|libxlog.so \
    /system/lib/libcam.exif.so|libxlog.so \
    /system/lib/libcam.paramsmgr.so|libxlog.so \
    /system/lib/libcam_platform.so|libxlog.so \
    /system/lib/libcam_utils.so|libmtk_symbols.so \
    /system/lib/libcam.utils.so|libxlog.so \
    /system/lib/libcam_utils.so|libxlog.so \
    /system/lib/libdrmmtkutil.so|libmtk_symbols.so \
    /system/lib/libfeatureio.so|libxlog.so \
    /system/lib/libfmcust.so|libxlog.so \
    /system/lib/libGdmaScalerPipe.so|libxlog.so \
    /system/lib/libimageio.so|libxlog.so \
    /system/lib/libJpgDecPipe.so|libxlog.so \
    /system/lib/libJpgEncPipe.so|libxlog.so \
    /system/lib/libMali.so|libmtk_symbols.so \
    /system/lib/libMali.so|libxlog.so \
    /system/lib/libmdloggerrecycle.so|libxlog.so \
    /system/lib/libmpodecoder.so|libxlog.so \
    /system/lib/libmpoencoder.so|libxlog.so \
    /system/lib/libmpo.so|libxlog.so \
    /system/lib/libMtkOmxVdec.so|libmtk_symbols.so \
    /system/lib/libMtkOmxVdec.so|libxlog.so \
    /system/lib/libMtkOmxVenc.so|libmtk_symbols.so \
    /system/lib/libMtkOmxVenc.so|libxlog.so \
    /system/lib/libmtkplayer.so|libxlog.so \
    /system/lib/libMtkVideoTranscoder.so|libmtk_symbols.so \
    /system/lib/librilmtkmd2.so|libmtk_symbols.so \
    /system/lib/librilmtk.so|libmtk_symbols.so \
    /system/lib/libssladp.so|libmtk_symbols.so \
    /system/lib/libssladp.so|libxlog.so \
    /system/lib/libSwJpgCodec.so|libxlog.so \
    /system/lib/libvcodecdrv.so|libxlog.so \
    /system/lib/libvcodec_utility.so|libxlog.so \
    /system/vendor/bin/hw/rild|libmtk_symbols.so \
    /system/vendor/lib/libwvm.so|libmtk_symbols.so \
    /system/vendor/lib/libWVStreamControlAPI_L3.so|libmtk_symbols.so \
    /system/xbin/BGW|libxlog.so \
    /system/xbin/libmnlp_mt6572|libxlog.so \
    /system/xbin/mnld|libxlog.so

# Boot image: write it with dd (see releasetools.py)
TARGET_RELEASETOOLS_EXTENSIONS := $(LOCAL_PATH)

# Bootloader
TARGET_BOOTLOADER_BOARD_NAME := MT6572

TARGET_USERIMAGES_USE_EXT4:=true
TARGET_USERIMAGES_SPARSE_EXT_DISABLED := false

# Assert
TARGET_OTA_ASSERT_DEVICE := v815w,P172R10

# MTK HARDWARE
OLD_KERNEL := true
NVRAM_WARNING := true
BOARD_HAS_MTK_HARDWARE := true
MTK_HARDWARE := true
BOARD_USES_LEGACY_MTK_AV_BLOB := true
BOARD_GLOBAL_CFLAGS += -DMTK_HARDWARE -DADD_LEGACY_ACQUIRE_BUFFER_SYMBOL
BOARD_GLOBAL_CPPFLAGS += -DMTK_HARDWARE
BLOCK_BASED_OTA := false

# RIL
BOARD_RIL_CLASS := ../../../$(LOCAL_PATH)/ril/

BOARD_CONNECTIVITY_VENDOR := MediaTek
BOARD_CONNECTIVITY_MODULE := conn_soc

# Partitions & Image
BOARD_BOOTIMAGE_PARTITION_SIZE := 6291456
# BOARD_RECOVERYIMAGE_PARTITION_SIZE := 6291456  (see Recovery below)
BOARD_SYSTEMIMAGE_PARTITION_SIZE := 891289600
# usrdata is 0x52BF0000 in the PMT; the end overlaps FAT/BMTPOOL, LOS never writes an image there
BOARD_USERDATAIMAGE_PARTITION_SIZE := 1388314624
BOARD_CACHEIMAGE_PARTITION_SIZE := 236978176
BOARD_CACHEIMAGE_TYPE := ext4
BOARD_FLASH_BLOCK_SIZE := 131072


TARGET_KMODULES := true

BOARD_GLOBAL_CFLAGS += -DDISABLE_HW_ID_MATCH_CHECK
TARGET_RUNNING_WITHOUT_SYNC_FRAMEWORK := true

# Kernel 
BOARD_KERNEL_CMDLINE := androidboot.selinux=permissive
BOARD_KERNEL_BASE := 0x10000000
BOARD_KERNEL_PAGESIZE := 2048
# The kernel built from source (github.com/loque036/android_kernel_zte_v815w, branch oreo: binder
# with hwbinder/vndbinder, seccomp filters). tools/build-kernel.sh builds it and puts it here; the
# file is not in git.
TARGET_PREBUILT_KERNEL := $(LOCAL_PATH)/prebuilt/kernel
BOARD_KERNEL_IMAGE_NAME := zImage

# Android 8.1: the kernel speaks the 64-bit binder interface (CONFIG_ANDROID_BINDER_IPC_32BIT off)
TARGET_USES_64_BIT_BINDER := true

# HIDL: no Treble; the KitKat HALs run behind the passthrough HIDL wrappers listed here
DEVICE_MANIFEST_FILE := $(LOCAL_PATH)/configs/manifest.xml
BOARD_CUSTOM_MKBOOTIMG := mtkbootimg
BOARD_CUSTOM_BOOTIMG_MK := $(LOCAL_PATH)/bootimg.mk
BOARD_CUSTOM_BOOTIMG := true
BOARD_MKBOOTIMG_ARGS := --mtk 1

TARGET_USE_CUSTOM_LUN_FILE_PATH := "/sys/devices/virtual/android_usb/android0/f_mass_storage/lun%d/file"

# Recovery: TWRP for this phone is its own tree (android_device_zte_v815w-twrp). The in-tree
# recovery is still built, because the OTA tools need its fstab, but it is never flashed: it came out
# 8.4 MB, so BOARD_RECOVERYIMAGE_PARTITION_SIZE (6291456) is left unset to skip the size check, and
# flash_recovery never runs (disabled in init.rc, and LineageOS 14.1 comments out its
# persist.sys.recovery_update trigger), so the installed TWRP stays.

# TWRP
TARGET_NO_TWO_STEP_RECOVERY := true
TW_USE_MODEL_HARDWARE_ID_FOR_DEVICE_ID := true
BOARD_HAS_NO_SELECT_BUTTON := true
TW_NO_REBOOT_BOOTLOADER := true
TARGET_RECOVERY_FSTAB := $(LOCAL_PATH)/rootdir/recovery.fstab
TARGET_RECOVERY_DEVICE_DIRS += $(LOCAL_PATH)
TW_THEME := portrait_mdpi
RECOVERY_GRAPHICS_USE_LINELENGTH := true
TW_BRIGHTNESS_PATH := /sys/devices/platform/leds-mt65xx/leds/lcd-backlight/brightness
TARGET_USE_CUSTOM_LUN_FILE_PATH := /sys/devices/platform/mt_usb/musb-hdrc.0/gadget/lun%d/file
TW_MAX_BRIGHTNESS := 255
RECOVERY_SDCARD_ON_DATA := true
TW_DEFAULT_EXTERNAL_STORAGE := true
TW_CRYPTO_FS_TYPE := "ext4"
TW_CRYPTO_REAL_BLKDEV := "/dev/block/mmcblk0p6"
TW_CRYPTO_MNT_POINT := "/data"
TW_CRYPTO_FS_OPTIONS := "nosuid,nodev,noatime,discard,noauto_da_alloc,data=ordered"
TW_NO_USB_STORAGE := true
TW_EXCLUDE_SUPERSU := true
TW_INCLUDE_FB2PNG := true
TW_CUSTOM_CPU_TEMP_PATH := /sys/class/thermal/thermal_zone4/temp

# Bluetooth
BOARD_HAVE_BLUETOOTH := true
BOARD_HAVE_BLUETOOTH_MTK := true
BOARD_BLUETOOTH_DOES_NOT_USE_RFKILL := true
BOARD_BLUETOOTH_BDROID_BUILDCFG_INCLUDE_DIR := $(LOCAL_PATH)/bluetooth

# Sensors
TARGET_NO_SENSOR_PERMISSION_CHECK := true

# Offline charging
BOARD_CHARGING_MODE_BOOTING_LPM := /sys/class/BOOT/BOOT/boot/boot_mode
BACKLIGHT_PATH := /sys/class/leds/lcd-backlight/brightness
BOARD_CHARGER_ENABLE_SUSPEND := true
BOARD_CHARGER_SHOW_PERCENTAGE := true

# EGL settings
BOARD_EGL_CFG := $(LOCAL_PATH)/configs/egl.cfg
USE_OPENGL_RENDERER := true
BOARD_EGL_WORKAROUND_BUG_10194508 := true
BOARD_EGL_NEEDS_HANDLE_VALUE := true
BOARD_EGL_NEEDS_FNW := true
TARGET_REQUIRES_SYNCHRONOUS_SETSURFACE := true

# GPS
# TARGET_SPECIFIC_HEADER_PATH := $(LOCAL_PATH)/include

# WIFI
WPA_SUPPLICANT_VERSION := VER_0_8_X
BOARD_HOSTAPD_DRIVER := NL80211
BOARD_HOSTAPD_PRIVATE_LIB := lib_driver_cmd_mt66xx
BOARD_WPA_SUPPLICANT_DRIVER := NL80211
BOARD_WPA_SUPPLICANT_PRIVATE_LIB := lib_driver_cmd_mt66xx
WIFI_DRIVER_FW_PATH_PARAM:="/dev/wmtWifi"
WIFI_DRIVER_FW_PATH_STA:=STA
WIFI_DRIVER_FW_PATH_AP:=AP
WIFI_DRIVER_FW_PATH_P2P:=P2P
# Vendor HAL (wifi_hal/) and driver power through /dev/wmtWifi
BOARD_WLAN_DEVICE := MediaTek
WIFI_DRIVER_STATE_CTRL_PARAM := /dev/wmtWifi
WIFI_DRIVER_STATE_ON := 1
WIFI_DRIVER_STATE_OFF := 0

# Display
TARGET_BOOTANIMATION_MULTITHREAD_DECODE := true

# Disable memcpy opt (for audio libraries)
TARGET_CPU_MEMCPY_OPT_DISABLE := true

# Enable Minikin text layout engine (will be the default soon)
USE_MINIKIN := true

# Selinux
# Literal path: BOARD_SEPOLICY_DIRS is expanded late, in system/sepolicy, where LOCAL_PATH is
# different. With $(LOCAL_PATH) this folder was silently left out of every build up to 21.
# The 7.1 policy in sepolicy/ is not ported to Oreo yet; init runs permissive (system/core 0003).
# BOARD_SEPOLICY_DIRS += device/zte/v815w/sepolicy
SELINUX_IGNORE_NEVERALLOWS := true

# Policy format 30 (ioctl extended permissions): the kernel built from source supports it (SELinux
# backports on the oreo branch); the stock kernel only went to 26.
