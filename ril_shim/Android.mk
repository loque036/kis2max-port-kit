LOCAL_PATH := $(call my-dir)

# Takes the place of the stock librilmtk.so (same name: the stock mtk-ril.so links against it).
include $(CLEAR_VARS)
LOCAL_MODULE := librilmtk
LOCAL_MODULE_TAGS := optional
LOCAL_SRC_FILES := ril_shim.cpp
LOCAL_C_INCLUDES := hardware/ril/include
LOCAL_SHARED_LIBRARIES := liblog libcutils libdl
LOCAL_CFLAGS := -Wall -Werror -Wno-unused-parameter
include $(BUILD_SHARED_LIBRARY)
