LOCAL_PATH := $(call my-dir)

# Picked by frameworks/opt/net/wifi/libwifi_hal when
# BOARD_WLAN_DEVICE := MediaTek, and linked whole into libwifi-hal.
include $(CLEAR_VARS)
LOCAL_MODULE := libwifi-hal-mt66xx
LOCAL_VENDOR_MODULE := true
LOCAL_SRC_FILES := wifi_hal_mt66xx.cpp
LOCAL_HEADER_LIBRARIES := libhardware_legacy_headers
LOCAL_CFLAGS := -Wall -Werror -Wno-unused-parameter
include $(BUILD_STATIC_LIBRARY)
