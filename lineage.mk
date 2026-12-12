# Release name
PRODUCT_RELEASE_NAME := v815w

# Inherit some common LineageOS stuff.
$(call inherit-product, vendor/lineage/config/common_full_phone.mk)

# Inherit device configuration
$(call inherit-product, device/zte/v815w/device_v815w.mk)

# Locales
PRODUCT_LOCALES := es_ES en_US en_GB ca_ES gl_ES eu_ES pt_PT fr_FR de_DE it_IT

## Device identifier. This must come after all inclusions
PRODUCT_DEVICE := v815w
PRODUCT_NAME := lineage_v815w
PRODUCT_BRAND := ZTE
PRODUCT_MODEL := ZTE Kis II Max
PRODUCT_MANUFACTURER := ZTE

