LOCAL_PATH := $(call my-dir)

include $(CLEAR_VARS)

ALL_PREBUILT += $(INSTALLED_KERNEL_TARGET)

ifneq ($(TARGET_PREBUILT_KERNEL),)
$(TARGET_OUT_INTERMEDIATES)/KERNEL_OBJ/usr:
	mkdir -p $@
endif

# The stock kernel with the hotspot fix (see BoardConfig.mk)
$(TARGET_PREBUILT_KERNEL): $(LOCAL_PATH)/kernel $(LOCAL_PATH)/tools/patch-stock-kernel.py
	mkdir -p $(dir $@)
	python3 $(word 2,$^) $< $@

# include the non-open-source counterpart to this file
-include vendor/zte/v815w/AndroidBoardVendor.mk
