# MediaTek's half of KitKat's libcamera_client (MtkCameraParameters). The stock camera HAL libraries
# import these constants; BoardConfig.mk loads this library next to them (TARGET_LD_SHIM_LIBS).
LOCAL_PATH := $(call my-dir)

include $(CLEAR_VARS)
LOCAL_MODULE := libmtk_camera
LOCAL_SRC_FILES := MtkCameraParameters.cpp
LOCAL_SHARED_LIBRARIES := libcamera_client libcutils libutils liblog
LOCAL_CFLAGS := -Wall -Wno-unused-parameter
include $(BUILD_SHARED_LIBRARY)
