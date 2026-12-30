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

# Android 17 QPR2 (26Q4) netd.c gates 7.3+ BPF programs on API >= 27Q2,
# leaving (kernel 7.4, API 26Q4) with no matching ingress/egress/sockopt
# programs and triggering reboot,netd1shot-fail. Override BPF kver to
# 6.18.9 LTS so NetBpfLoad loads the 6.12.75..7.3 QPR2 BPF programs.
PRODUCT_PRODUCT_PROPERTIES += \
    ro.bpf.kver_override=6.18.9
