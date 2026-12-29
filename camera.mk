#
# SPDX-FileCopyrightText: The LineageOS Project
# SPDX-License-Identifier: Apache-2.0
#
# Stock Xiaomi POCO F3 (alioth, SM8250) CamX / CHI camera stack over mainline
# Linux 7.4 + out-of-tree camera-kernel (camera.ko + synx) + QTI sm8850 Gralloc.
#

ALIOTH_VENDOR_PATH := vendor/xiaomi/alioth/proprietary/vendor
SM8250_COMMON_VENDOR_PATH := vendor/xiaomi/sm8250-common/proprietary/vendor

# Pin camera HAL module lookup to camera.qcom.so even when camhidl_shim
# reports ro.board.platform=kona to Xiaomi Symphony/QSPOWER libraries.
# Bypass ArcSoft Super Low Light RAW GPU/HVX processing on mainline so
# Night mode saves frames cleanly without proprietary Adreno OpenCL/CDSP.
PRODUCT_VENDOR_PROPERTIES += \
    ro.hardware.camera=qcom \
    persist.vendor.camera.sll.bypass=1

# Camera provider HAL (HIDL 2.4 legacy/0 with in-process mapper/postproc shim) + CPU OpenCL
PRODUCT_PACKAGES += \
    android.hardware.camera.provider@2.4-impl \
    android.hardware.camera.provider@2.4-service_64.alioth \
    libOpenCL_cpu \
    libpiex_shim \
    libqti-perfd-client

# Vendor compat libraries required by stock CamX / CHI / feature2 / ArcSoft blobs
PRODUCT_PACKAGES += \
    android.hardware.graphics.mapper@2.0.vendor \
    android.hardware.graphics.mapper@2.1.vendor \
    android.hardware.graphics.mapper@3.0.vendor \
    libexpat.vendor \
    libhidltransport.vendor \
    libhwbinder.vendor \
    libprotobuf-cpp-full-3.9.1-vendorcompat \
    libprotobuf-cpp-lite-3.9.1-vendorcompat \
    vendor.display.config@1.0.vendor \
    vendor.display.config@1.1.vendor \
    vendor.display.config@1.2.vendor \
    vendor.display.config@1.3.vendor \
    vendor.display.config@1.4.vendor \
    vendor.display.config@1.5.vendor \
    vendor.display.config@1.6.vendor \
    vendor.display.config@1.7.vendor \
    vendor.display.config@1.8.vendor \
    vendor.display.config@1.9.vendor \
    vendor.display.config@2.0.vendor \
    vendor.qti.hardware.camera.postproc@1.0.vendor \
    vendor.qti.hardware.display.mapper@1.0.vendor \
    vendor.qti.hardware.display.mapper@2.0.vendor \
    vendor.qti.hardware.display.mapper@3.0.vendor \
    vendor.qti.hardware.display.mapperextensions@1.0.vendor \
    vendor.qti.hardware.display.mapperextensions@1.1.vendor

# CamX runtime override config, SenseTime license, public libs & camera feature permissions
PRODUCT_COPY_FILES += \
    $(DEVICE_PATH)/configs/camera/camxoverridesettings.txt:$(TARGET_COPY_OUT_VENDOR)/etc/camera/camxoverridesettings.txt \
    $(DEVICE_PATH)/configs/camera/camera_cnf.txt:$(TARGET_COPY_OUT_VENDOR)/etc/camera/camera_cnf.txt \
    $(DEVICE_PATH)/configs/public.libraries.txt:$(TARGET_COPY_OUT_VENDOR)/etc/public.libraries.txt \
    frameworks/native/data/etc/android.hardware.camera.flash-autofocus.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.camera.flash-autofocus.xml \
    frameworks/native/data/etc/android.hardware.camera.front.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.camera.front.xml \
    frameworks/native/data/etc/android.hardware.camera.full.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.camera.full.xml \
    frameworks/native/data/etc/android.hardware.camera.raw.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.camera.raw.xml

# Stock POCO F3 camera firmware, HAL, CHI, tuning, sensor & algo blobs
PRODUCT_COPY_FILES += \
    $(ALIOTH_VENDOR_PATH)/firmware/CAMERA_ICP.elf:$(TARGET_COPY_OUT_VENDOR)/firmware/CAMERA_ICP.elf \
    $(ALIOTH_VENDOR_PATH)/lib/rfsa/adsp/libarcsoft_hdrplus_hvx_skel.so:$(TARGET_COPY_OUT_VENDOR)/lib/rfsa/adsp/libarcsoft_hdrplus_hvx_skel.so \
    $(ALIOTH_VENDOR_PATH)/lib/rfsa/adsp/libcamera_nn_skel.so:$(TARGET_COPY_OUT_VENDOR)/lib/rfsa/adsp/libcamera_nn_skel.so \
    $(ALIOTH_VENDOR_PATH)/lib/rfsa/adsp/libmialgo_rfs_cdsp_skel.so:$(TARGET_COPY_OUT_VENDOR)/lib/rfsa/adsp/libmialgo_rfs_cdsp_skel.so \
    $(ALIOTH_VENDOR_PATH)/lib64/hw/camera.qcom.so:$(TARGET_COPY_OUT_VENDOR)/lib64/hw/camera.qcom.so \
    $(ALIOTH_VENDOR_PATH)/lib64/hw/com.qti.chi.override.so:$(TARGET_COPY_OUT_VENDOR)/lib64/hw/com.qti.chi.override.so \
    $(SM8250_COMMON_VENDOR_PATH)/lib64/libcdsprpc.so:$(TARGET_COPY_OUT_VENDOR)/lib64/libcdsprpc.so \
    $(SM8250_COMMON_VENDOR_PATH)/lib64/libqmi_cci.so:$(TARGET_COPY_OUT_VENDOR)/lib64/libqmi_cci.so \
    $(SM8250_COMMON_VENDOR_PATH)/lib64/libqmi_common_so.so:$(TARGET_COPY_OUT_VENDOR)/lib64/libqmi_common_so.so \
    $(SM8250_COMMON_VENDOR_PATH)/lib64/libqmi_encdec.so:$(TARGET_COPY_OUT_VENDOR)/lib64/libqmi_encdec.so \
    $(SM8250_COMMON_VENDOR_PATH)/lib64/vendor.qti.hardware.dsp@1.0.so:$(TARGET_COPY_OUT_VENDOR)/lib64/vendor.qti.hardware.dsp@1.0.so \
    $(SM8250_COMMON_VENDOR_PATH)/lib64/vendor.qti.hardware.vpp@1.1.so:$(TARGET_COPY_OUT_VENDOR)/lib64/vendor.qti.hardware.vpp@1.1.so \
    $(SM8250_COMMON_VENDOR_PATH)/lib64/vendor.qti.hardware.vpp@1.2.so:$(TARGET_COPY_OUT_VENDOR)/lib64/vendor.qti.hardware.vpp@1.2.so \
    $(call find-copy-subdir-files,*,$(ALIOTH_VENDOR_PATH)/camera,$(TARGET_COPY_OUT_VENDOR)/camera) \
    $(filter-out %/camxoverridesettings.txt,$(call find-copy-subdir-files,*,$(ALIOTH_VENDOR_PATH)/etc/camera,$(TARGET_COPY_OUT_VENDOR)/etc/camera)) \
    $(call find-copy-subdir-files,*,$(ALIOTH_VENDOR_PATH)/lib64/camera,$(TARGET_COPY_OUT_VENDOR)/lib64/camera)

# Copy 64-bit vendor camera shared libraries while excluding sensor/SSC/NFC/ultrasound
# libraries so they do not conflict with mainline libssc and sensors HAL.
ALIOTH_CAMERA_LIB64_EXCLUDES := \
    libsensorcal.so \
    libsn100u_fw.so \
    libsns_device_mode_stub.so \
    libsnsdiaglog.so \
    libsns_fastRPC_util.so \
    libsns_low_lat_stream_stub.so \
    libsns_registry_skel.so \
    libssccalapi.so \
    libssc_default_listener.so \
    libssc.so \
    libultrasound.so \
    sensors.elliptic.so \
    sensors.mius.proximity.so \
    sensors.ssc.so \
    sensors.touch.so \
    vendor.qti.hardware.sensorscalibrate@1.0.so

PRODUCT_COPY_FILES += \
    $(foreach lib,$(filter-out $(addprefix $(ALIOTH_VENDOR_PATH)/lib64/,$(ALIOTH_CAMERA_LIB64_EXCLUDES)),$(wildcard $(ALIOTH_VENDOR_PATH)/lib64/*.so)),$(lib):$(TARGET_COPY_OUT_VENDOR)/lib64/$(notdir $(lib)))
