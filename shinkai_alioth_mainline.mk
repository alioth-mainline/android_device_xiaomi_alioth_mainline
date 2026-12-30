#
# SPDX-FileCopyrightText: The LineageOS Project
# SPDX-License-Identifier: Apache-2.0
#

# Inherit from those products. Most specific first.
$(call inherit-product, $(SRC_TARGET_DIR)/product/core_64_bit_only.mk)
$(call inherit-product, $(SRC_TARGET_DIR)/product/full_base_telephony.mk)

# Inherit some common Shinkai stuff.
$(call inherit-product, vendor/custom/config/common_full_phone.mk)

# Inherit from device
$(call inherit-product, device/xiaomi/alioth_mainline/device.mk)

SHINKAI_MAINTAINER := romiyusnandar

PRODUCT_NAME := shinkai_alioth_mainline
PRODUCT_DEVICE := alioth_mainline
PRODUCT_BRAND := POCO
PRODUCT_MANUFACTURER := Xiaomi
PRODUCT_MODEL := POCO F3

# Expose standard alioth device name in Build.DEVICE so stock apps like
# MiuiCamera resolve com.mi.device.Alioth and device_features/alioth.xml.
PRODUCT_BUILD_PROP_OVERRIDES += \
    DeviceName=alioth
