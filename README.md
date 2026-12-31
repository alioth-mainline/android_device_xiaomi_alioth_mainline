# Android device tree for Xiaomi POCO F3 / Redmi K40 / Mi 11X (`alioth`) running mainline kernel

Mainline-style Android 17 (LineageOS 24.0) device tree for the Xiaomi POCO F3 /
Redmi K40 / Mi 11X (`alioth`, Qualcomm SM8250-AC / Snapdragon 870) on Linux 7.4.

## Status

| Feature | Works | Notes |
|---------|-------|-------|
| Boot | yes | Boot header v3 (`boot` + `vendor_boot`), A/B dynamic partitions (`super`), EROFS, SELinux Enforcing |
| Display | yes | 120 Hz Samsung E4 AMOLED (`1080x2400` DSC cmd), Mesa Freedreno / Turnip Vulkan 1.3 + `drm_hwcomposer-upstream` |
| Touch | yes | FocalTech FT8756 over SPI |
| Audio | yes | Mainline Audio HAL + ALSA UCM2 (`Xiaomi/Alioth`, dual CS35L41 amps + WCD938x mic), Dolby Atmos, AOSP BT Audio AIDL |
| Media / Video | yes | Hardware decode/encode via Qualcomm Venus V4L2 Codec2 (`H.264`, `HEVC`, `VP8`, `VP9`) |
| Wi-Fi / Bluetooth | yes | QCA6390 (`ath11k_pci` via `libwifi-hal-desktop`, Wi-Fi + Hotspot concurrency), Bluetooth via `hci_qca` + `bdaddr` |
| Sensors | yes | Mainline Sensors HAL + `libssc` over SLPI (`hexagonrpcd-sdsp`) |
| GNSS | yes | QMI LOC over QRTR (`com.android.hardware.gnss.kona` APEX + XTRA3 PSDS) |
| NFC | yes | NXP SN100T (`android.hardware.nfc-service.nxp`) |
| Vibrator | yes | AW8697 X-axis LRA |
| Fingerprint | yes | Side-mounted FPC1540 (`android.hardware.biometrics.fingerprint-service.alioth` over QTEE) |
| Camera | partial | Stock CamX/CHI HIDL 2.4 over `camera-kernel` + QTI `sm8850` Gralloc; Aperture works for main/front/macro, ultrawide and MiuiCamera remain WIP |
| Modem / RIL | yes | External SDX55M over PCIe/MHI (`com.android.hardware.radio.qmi` Pure-QMI Rust AIDL v5 APEX + `generic-ims`: 5G NR, 4G LTE, VoLTE/VoNR, SMS, Dual-SIM) |
| USB / Charging | yes | USB-C PD (`pm8150b` SMB5 + TCPM), ADB/MTP, battery & fast charging |
| Storage (UFS) | yes | UFS 3.1 HS-G4 2-lane with QCOM Inline Crypto Engine (ICE) and WriteBooster |
| Security | yes | Stock Keymaster 4.1 & Gatekeeper 1.0 over `external/qcomtee` |
| Thermal / PowerStats | yes | Mainline Rust Thermal HAL (`VIRTUAL-SKIN` + PMIC/TSENS) and PowerStats HAL |
| Deep sleep | yes | `s2idle` (`TARGET_SUPPORTS_SUSPEND := true`) |

## Additional repositories required to build

Use the drop-in local manifest from `https://github.com/romiyusnandar/local_manifests_alioth_mainline`
(branch `lineage-24.0`) alongside `me-cafebabe-aosp-mainline/local_manifests` (`lineage-24.0`).

| Path | Source | Branch |
|------|--------|--------|
| `kernel/mainline/sm8250-mainline` | `https://github.com/alioth-mainline/android_kernel_mainline_sm8250-mainline` | `alioth-v7.4` |
| `vendor/qcom/opensource/camera-kernel` | `https://github.com/alioth-mainline/android_vendor_qcom_opensource_camera-kernel` | `alioth-7.4` |
| `hardware/mainline/xiaomi` | `https://github.com/alioth-mainline/android_hardware_mainline_xiaomi` | `lineage-24.0` |
| `vendor/xiaomi/alioth` | `https://github.com/alioth-mainline/android_vendor_xiaomi_alioth` | `lineage-24.0` |
| `vendor/xiaomi/sm8250-common` | `https://github.com/alioth-mainline/android_vendor_xiaomi_sm8250-common` | `lineage-24.0` |

## Kernel

Uses mainline Linux `7.4` (`alioth-v7.4`, with optional KernelSU variant on
`alioth-v7.4-ksu`).

## Build

    source build/envsetup.sh
    breakfast alioth_mainline
    m bacon

## Known issues

- Camera: MiuiCamera is not yet stable on mainline (proprietary Adreno OpenCL /
  CDSP post-processing dependencies); Aperture is shipped by default while
  ultrawide and auxiliary lens tuning remain in progress.
