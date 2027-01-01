#
# SPDX-FileCopyrightText: The LineageOS Project
# SPDX-License-Identifier: Apache-2.0
#

DEVICE_PATH := device/xiaomi/alioth_mainline

# Preauthorize the bringup PC on debuggable builds.
PRODUCT_ADB_KEYS += $(DEVICE_PATH)/configs/adbkey.pub

# A/B (must be set before inheriting mainline/qcom-common so A/B OTA & Boot HAL are enabled)
AB_OTA_UPDATER := true

# Bringup flags
TARGET_INITIAL_BRINGUP := false
OVERRIDE_PRODUCT_COMPRESSED_APEX := false
TARGET_HAS_IR := true
TARGET_HAS_VIBRATOR := true
# Deep sleep (s2idle): fastrpc freezer fix, QCA6390 WoW/no-D3, DWC3 wakelock, camcc runtime PM
TARGET_SUPPORTS_SUSPEND := true

# Camera (Stock POCO F3 CamX / CHI over out-of-tree Titan 480 camera-kernel)
TARGET_CAMERA_PROVIDER_HAL := none

# Graphics (Adreno A650 hardware acceleration via Mesa Freedreno/Turnip Vulkan 1.4 + QTI sm8850 Gralloc)
TARGET_GRAPHICS := mesa
TARGET_GRAPHICS_ALLOCATOR_HAL := qti
TARGET_GRAPHICS_COMPOSER_HAL := drm_hwcomposer
PRODUCT_COPY_FILES += \
    frameworks/native/data/etc/android.hardware.vulkan.version-1_4.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.vulkan.version.xml

# Health (real PM8150B charger + QCOM FG + DS28E16 battery in 7.4-rc3 kernel)
TARGET_HEALTH_HAL := default-aidl

# GNSS (upstream me-cafebabe kona QMI-LOC vendor APEX)
TARGET_GNSS_HAL := kona

# Power (LineageOS libperfmgr AIDL HAL with ADPF + SM8250-AC powerhint.json)
TARGET_POWER_HAL := perfmgr-lineage

# Media (Venus /dev/video0 enc, /dev/video1 dec via V4L2 Codec2 HAL + QTI Gralloc)
# Copy device media_codecs_c2.xml before inheriting mainline/qcom-common so our
# H.264/HEVC encoder + VP8 decoder entries win over qcom-common's decoder-only XML.
TARGET_MEDIA_C2_HAL := v4l2_codec2
TARGET_V4L2_CODEC2_USE_EXAMPLE_CONFIGURATION := false
TARGET_MEDIA_USE_CUSTOM_PROFILES := true
PRODUCT_COPY_FILES += \
    $(DEVICE_PATH)/media/media_codecs_c2.xml:$(TARGET_COPY_OUT_VENDOR)/etc/media_codecs_c2.xml \
    $(DEVICE_PATH)/media/media_codecs_performance_c2.xml:$(TARGET_COPY_OUT_VENDOR)/etc/media_codecs_performance_c2.xml \
    $(DEVICE_PATH)/media/media_profiles_V1_0.xml:$(TARGET_COPY_OUT_VENDOR)/etc/media_profiles_V1_0.xml

# Wi-Fi (QCA6390 ath11k WoWLAN & deep-sleep recovery templates + pure-nl80211 IWifi AIDL HAL;
# placed before inheriting mainline/qcom-common so device configs win)
TARGET_WIFI_HAL := none
PRODUCT_PACKAGES += \
    android.hardware.wifi-service

PRODUCT_COPY_FILES += \
    $(DEVICE_PATH)/configs/wifi/wpa_supplicant.conf:$(TARGET_COPY_OUT_VENDOR)/etc/wifi/wpa_supplicant.conf \
    $(DEVICE_PATH)/configs/wifi/wpa_supplicant_overlay.conf:$(TARGET_COPY_OUT_VENDOR)/etc/wifi/wpa_supplicant_overlay.conf \
    frameworks/native/data/etc/android.hardware.wifi.direct.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.wifi.direct.xml \
    frameworks/native/data/etc/android.hardware.wifi.passpoint.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.wifi.passpoint.xml

# Radio (SDX55M 5G modem via Pure-QMI Rust AIDL v5 APEX + open AOSP generic-ims)
TARGET_RADIO_HAL := none
PRODUCT_VENDOR_PROPERTIES += \
    ro.telephony.default_network=33,33

PRODUCT_SYSTEM_EXT_PROPERTIES += \
    persist.radio.is_vonr_enabled_0=true \
    persist.radio.is_vonr_enabled_1=true

# memfd (system-owned property; vendor_init cannot set use_memfd_prop under enforcing)
PRODUCT_SYSTEM_PROPERTIES += \
    sys.use_memfd=true

# Sensors (SLPI via libssc + hexagonrpcd-sdsp; omit sensors/config/ so SLPI
# loads the pre-parsed persist registry without writing temp.json to read-only HexagonFS)
PRODUCT_COPY_FILES += \
    $(call find-copy-subdir-files,*,$(DEVICE_PATH)/socinfo/,$(TARGET_COPY_OUT_VENDOR)/etc/hexagonrpcd-root/socinfo/) \
    $(DEVICE_PATH)/sensors/sns_reg.conf:$(TARGET_COPY_OUT_VENDOR)/etc/hexagonrpcd-root/sensors/sns_reg.conf

# Audio effects (use custom audio_effects.xml with Dolby Atmos)
TARGET_AUDIO_EFFECT_HAL_LEGACY_USE_AOSP_DEFAULT_EFFECTS := false

# SoC
TARGET_QCOM_SOC := sm8250-ac

# Inherit from mainline/qcom-common
$(call inherit-product, device/mainline/qcom-common/mainline_qcom-common.mk)

# AAPT
PRODUCT_AAPT_CONFIG := normal
PRODUCT_AAPT_PREF_CONFIG := xxhdpi

# Audio
TARGET_AUDIO_MAINLINE_UCM_PROFILES := sm8250
PRODUCT_COPY_FILES += \
    $(DEVICE_PATH)/audio/audio_effects.xml:$(TARGET_COPY_OUT_VENDOR)/etc/audio_effects.xml \
    $(DEVICE_PATH)/audio/ucm2/conf.d/sm8250/xiaomi-alioth.conf:$(TARGET_COPY_OUT_VENDOR)/etc/alsa/ucm2/conf.d/sm8250/xiaomi-alioth.conf \
    $(DEVICE_PATH)/audio/ucm2/Xiaomi/Alioth/Alioth.conf:$(TARGET_COPY_OUT_VENDOR)/etc/alsa/ucm2/Xiaomi/Alioth/Alioth.conf \
    $(DEVICE_PATH)/audio/ucm2/Xiaomi/Alioth/HiFi.conf:$(TARGET_COPY_OUT_VENDOR)/etc/alsa/ucm2/Xiaomi/Alioth/HiFi.conf

PRODUCT_PACKAGES += \
    hwservicemanager \
    libbundlewrapper \
    libreverbwrapper \
    libvisualizer \
    libdownmix \
    libldnhncr \
    libdynproc \
    libhapticgenerator

# Dolby Atmos & Stock CamX / CHI Camera (prebuilt blobs are 4KB-aligned)
PRODUCT_CHECK_PREBUILT_MAX_PAGE_SIZE := false
$(call inherit-product, $(DEVICE_PATH)/audio/dolby.mk)
$(call inherit-product, $(DEVICE_PATH)/camera.mk)
$(call inherit-product-if-exists, device/xiaomi/alioth-miuicamera/device.mk)

# Boot animation
TARGET_SCREEN_WIDTH := 1080
TARGET_SCREEN_HEIGHT := 2400
TARGET_BOOTANIMATION_HALF_RES := true

# Dalvik heap
$(call inherit-product, frameworks/native/build/phone-xhdpi-6144-dalvik-heap.mk)

# Dynamic partitions & Virtual A/B
PRODUCT_USE_DYNAMIC_PARTITIONS := true
$(call inherit-product, $(SRC_TARGET_DIR)/product/virtual_ab_ota/launch_with_vendor_ramdisk.mk)

# Firmware (Adreno A650 GPU + QCA6390 Wi-Fi/BT from upstream linux-firmware + Xiaomi-signed ZAP)
PRODUCT_COPY_FILES += \
    $(DEVICE_PATH)/firmware/qcom/a650_gmu.bin:$(TARGET_COPY_OUT_VENDOR)/firmware/qcom/a650_gmu.bin \
    $(DEVICE_PATH)/firmware/qcom/a650_sqe.fw:$(TARGET_COPY_OUT_VENDOR)/firmware/qcom/a650_sqe.fw \
    vendor/xiaomi/sm8250-common/proprietary/vendor/firmware/a650_zap.elf:$(TARGET_COPY_OUT_VENDOR)/firmware/qcom/sm8250/xiaomi/alioth/a650_zap.mbn \
    $(DEVICE_PATH)/firmware/ath11k/QCA6390/hw2.0/amss.bin:$(TARGET_COPY_OUT_VENDOR)/firmware/ath11k/QCA6390/hw2.0/amss.bin \
    $(DEVICE_PATH)/firmware/ath11k/QCA6390/hw2.0/m3.bin:$(TARGET_COPY_OUT_VENDOR)/firmware/ath11k/QCA6390/hw2.0/m3.bin \
    $(DEVICE_PATH)/firmware/ath11k/QCA6390/hw2.0/board-2.bin:$(TARGET_COPY_OUT_VENDOR)/firmware/ath11k/QCA6390/hw2.0/board-2.bin

PRODUCT_PACKAGES += \
    alioth_vendor_sdx55m_firmware_mountpoint \
    all_symlink_firmware_alioth_bt \
    all_symlink_firmware_alioth_fpc \
    all_symlink_firmware_alioth_sdx55m \
    all_symlink_firmware_alioth_slpi \
    all_symlink_firmware_alioth_venus \
    android.hardware.biometrics.fingerprint-service.alioth \
    android.hardware.power.stats-service.mainline-rs \
    android.hardware.thermal-service.mainline-rs \
    bdaddr \
    com.android.hardware.radio.qmi \
    libqdMetaData \
    mapper.qti \
    task_profiles.alioth.json \
    vendor.qti.hardware.display.allocator-service \
    ApertureOverlayAlioth \
    CarrierConfigOverlayAlioth \
    FrameworkResOverlayAlioth \
    LineageSDKOverlayAlioth \
    NfcOverlayAlioth \
    SettingsOverlayAlioth \
    SystemUIOverlayAlioth \
    WifiResOverlayAlioth

# Images
PRODUCT_BUILD_BOOT_IMAGE := true
PRODUCT_BUILD_VENDOR_BOOT_IMAGE := true

# Init
PRODUCT_PACKAGES += \
    fstab.alioth \
    fstab.alioth.vendor_ramdisk \
    init.alioth.rc \
    init.alioth.sdx55m.sh \
    init.alioth.slpi.sh \
    init.recovery.alioth.rc \
    ueventd.alioth.rc

# Kernel
PRODUCT_COPY_FILES += \
    $(DEVICE_PATH)/modprobe/modules.blocklist:$(TARGET_COPY_OUT_VENDOR_DLKM)/lib/modules/modules.blocklist

PRODUCT_PACKAGES += \
    modules.load.normal

PRODUCT_OTA_ENFORCE_VINTF_KERNEL_REQUIREMENTS := false

# IMS (Open AOSP VoLTE / VoNR / VoWiFi / RCS / Carrier Video Call)
$(call inherit-product, hardware/lineage/generic-ims/ims.mk)

# Media (Venus V4L2 Codec2; h264/hevc/vp9 decode, concurrent_instances, and c2-poolmask
# are already set by device/mainline/qcom-common)
PRODUCT_VENDOR_PROPERTIES += \
    ro.vendor.v4l2_codec2.decoder.supported.vp8=true \
    ro.vendor.v4l2_codec2.encoder.supported.h264=true \
    ro.vendor.v4l2_codec2.encoder.supported.hevc=true

# NFC (NXP SN100T over /dev/nq-nci)
PRODUCT_PACKAGES += \
    android.hardware.nfc2-service.nxp \
    NfcNci \
    Tag

PRODUCT_COPY_FILES += \
    $(DEVICE_PATH)/nfc/init.alioth.nfc.rc:$(TARGET_COPY_OUT_VENDOR)/etc/init/init.alioth.nfc.rc \
    $(DEVICE_PATH)/nfc/libnfc-nci.conf:$(TARGET_COPY_OUT_VENDOR)/etc/libnfc-nci.conf \
    $(DEVICE_PATH)/nfc/libnfc-nxp.conf:$(TARGET_COPY_OUT_VENDOR)/etc/libnfc-nxp.conf \
    $(DEVICE_PATH)/nfc/libnfc-nxp_RF.conf:$(TARGET_COPY_OUT_VENDOR)/libnfc-nxp_RF.conf \
    frameworks/native/data/etc/com.nxp.mifare.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/com.nxp.mifare.xml \
    frameworks/native/data/etc/android.hardware.nfc.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.nfc.xml \
    frameworks/native/data/etc/android.hardware.nfc.hce.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.nfc.hce.xml \
    frameworks/native/data/etc/android.hardware.nfc.hcef.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.nfc.hcef.xml

# PowerStats, Thermal & GNSS configs
PRODUCT_COPY_FILES += \
    $(DEVICE_PATH)/configs/gps_debug.conf:$(TARGET_COPY_OUT_VENDOR)/etc/gps_debug.conf \
    $(DEVICE_PATH)/configs/power_stats_config.json:$(TARGET_COPY_OUT_VENDOR)/etc/power_stats_config.json \
    $(DEVICE_PATH)/configs/thermal_info_config.json:$(TARGET_COPY_OUT_VENDOR)/etc/thermal_info_config.json

# Permissions (camera permissions are installed by camera.mk)
PRODUCT_COPY_FILES += \
    frameworks/native/data/etc/android.hardware.fingerprint.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.fingerprint.xml \
    frameworks/native/data/etc/android.hardware.telephony.calling.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.telephony.calling.xml \
    frameworks/native/data/etc/android.hardware.telephony.data.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.telephony.data.xml \
    frameworks/native/data/etc/android.hardware.telephony.gsm.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.telephony.gsm.xml \
    frameworks/native/data/etc/android.hardware.telephony.messaging.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.telephony.messaging.xml \
    frameworks/native/data/etc/android.hardware.telephony.radio.access.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.telephony.radio.access.xml \
    frameworks/native/data/etc/android.hardware.telephony.subscription.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.telephony.subscription.xml \
    frameworks/native/data/etc/android.hardware.touchscreen.multitouch.jazzhand.xml:$(TARGET_COPY_OUT_ODM)/etc/permissions/android.hardware.touchscreen.multitouch.jazzhand.xml

# Shipping API level (<= 33 keeps hwservicemanager enabled for Dolby HIDL DMS 2.0)
PRODUCT_SHIPPING_API_LEVEL := 33

# Soong namespaces
PRODUCT_SOONG_NAMESPACES += \
    $(DEVICE_PATH) \
    hardware/mainline/common \
    hardware/mainline/qcom-experimental \
    hardware/mainline/xiaomi \
    hardware/qcom-caf/sm8850 \
    kernel/mainline/configs
