/*
 * SPDX-FileCopyrightText: The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */

#define LOG_TAG "GnssHalAlioth"

#include "Gnss.h"

#include <android-base/logging.h>

namespace aidl::android::hardware::gnss {

using ndk::ScopedAStatus;

Gnss::Gnss() = default;

Gnss::~Gnss() {
    close();
}

std::shared_ptr<IGnssCallback> Gnss::getCallback() {
    std::lock_guard<std::mutex> lock(cbMutex_);
    return callback_;
}

ScopedAStatus Gnss::setCallback(const std::shared_ptr<IGnssCallback>& callback) {
    if (callback == nullptr) {
        return ScopedAStatus::fromServiceSpecificError(ERROR_INVALID_ARGUMENT);
    }

    {
        std::lock_guard<std::mutex> lock(cbMutex_);
        callback_ = callback;
    }

    QmiLocCallbacks qmiCallbacks{
            .onLocation =
                    [this](const GnssLocation& loc) {
                        auto cb = getCallback();
                        if (cb) {
                            cb->gnssLocationCb(loc);
                        }
                    },
            .onSvStatus =
                    [this](const std::vector<IGnssCallback::GnssSvInfo>& svList) {
                        if (!svStatusActive_) return;
                        auto cb = getCallback();
                        if (cb) {
                            cb->gnssSvStatusCb(svList);
                        }
                    },
            .onNmea =
                    [this](int64_t timestampMs, const std::string& nmea) {
                        if (!nmeaActive_) return;
                        auto cb = getCallback();
                        if (cb) {
                            cb->gnssNmeaCb(timestampMs, nmea);
                        }
                    },
    };
    locClient_.open(std::move(qmiCallbacks));

    const int32_t caps = IGnssCallback::CAPABILITY_SCHEDULING |
                         IGnssCallback::CAPABILITY_ON_DEMAND_TIME;
    callback->gnssSetCapabilitiesCb(caps);

    IGnssCallback::GnssSystemInfo sysInfo{};
    sysInfo.yearOfHw = 2020;
    sysInfo.name = "Qualcomm SDX55M QMI-LOC";
    callback->gnssSetSystemInfoCb(sysInfo);

    return ScopedAStatus::ok();
}

ScopedAStatus Gnss::close() {
    locClient_.stop();
    locClient_.close();
    std::lock_guard<std::mutex> lock(cbMutex_);
    callback_ = nullptr;
    return ScopedAStatus::ok();
}

ScopedAStatus Gnss::start() {
    auto cb = getCallback();
    if (!locClient_.start(minIntervalMs_.load())) {
        LOG(WARNING) << "QmiLocClient::start failed (modem may still be booting)";
        return ScopedAStatus::fromServiceSpecificError(ERROR_GENERIC);
    }
    if (cb) {
        cb->gnssStatusCb(IGnssCallback::GnssStatusValue::ENGINE_ON);
        cb->gnssStatusCb(IGnssCallback::GnssStatusValue::SESSION_BEGIN);
        cb->gnssRequestTimeCb();
    }
    return ScopedAStatus::ok();
}

ScopedAStatus Gnss::stop() {
    locClient_.stop();
    auto cb = getCallback();
    if (cb) {
        cb->gnssStatusCb(IGnssCallback::GnssStatusValue::SESSION_END);
        cb->gnssStatusCb(IGnssCallback::GnssStatusValue::ENGINE_OFF);
    }
    return ScopedAStatus::ok();
}

ScopedAStatus Gnss::injectTime(int64_t timeMs, int64_t /*timeReferenceMs*/,
                               int32_t uncertaintyMs) {
    locClient_.injectTime(timeMs, uncertaintyMs);
    return ScopedAStatus::ok();
}

ScopedAStatus Gnss::injectLocation(const GnssLocation& location) {
    if (location.gnssLocationFlags & GnssLocation::HAS_LAT_LONG) {
        const float horUnc = (location.gnssLocationFlags & GnssLocation::HAS_HORIZONTAL_ACCURACY)
                                     ? static_cast<float>(location.horizontalAccuracyMeters)
                                     : 50.0f;
        locClient_.injectPosition(location.latitudeDegrees, location.longitudeDegrees, horUnc);
    }
    return ScopedAStatus::ok();
}

ScopedAStatus Gnss::injectBestLocation(const GnssLocation& location) {
    return injectLocation(location);
}

ScopedAStatus Gnss::deleteAidingData(GnssAidingData /*aidingDataFlags*/) {
    return ScopedAStatus::ok();
}

ScopedAStatus Gnss::setPositionMode(const PositionModeOptions& options) {
    if (options.minIntervalMs > 0) {
        minIntervalMs_ = static_cast<uint32_t>(options.minIntervalMs);
    } else {
        minIntervalMs_ = 1000;
    }
    return ScopedAStatus::ok();
}

ScopedAStatus Gnss::startSvStatus() {
    svStatusActive_ = true;
    return ScopedAStatus::ok();
}

ScopedAStatus Gnss::stopSvStatus() {
    svStatusActive_ = false;
    return ScopedAStatus::ok();
}

ScopedAStatus Gnss::startNmea() {
    nmeaActive_ = true;
    return ScopedAStatus::ok();
}

ScopedAStatus Gnss::stopNmea() {
    nmeaActive_ = false;
    return ScopedAStatus::ok();
}

ScopedAStatus Gnss::getExtensionPsds(std::shared_ptr<IGnssPsds>* iGnssPsds) {
    *iGnssPsds = nullptr;
    return ScopedAStatus::fromExceptionCode(EX_UNSUPPORTED_OPERATION);
}

ScopedAStatus Gnss::getExtensionGnssConfiguration(
        std::shared_ptr<IGnssConfiguration>* iGnssConfiguration) {
    *iGnssConfiguration = nullptr;
    return ScopedAStatus::fromExceptionCode(EX_UNSUPPORTED_OPERATION);
}

ScopedAStatus Gnss::getExtensionGnssMeasurement(
        std::shared_ptr<IGnssMeasurementInterface>* iGnssMeasurement) {
    *iGnssMeasurement = nullptr;
    return ScopedAStatus::fromExceptionCode(EX_UNSUPPORTED_OPERATION);
}

ScopedAStatus Gnss::getExtensionGnssPowerIndication(
        std::shared_ptr<IGnssPowerIndication>* iGnssPowerIndication) {
    *iGnssPowerIndication = nullptr;
    return ScopedAStatus::fromExceptionCode(EX_UNSUPPORTED_OPERATION);
}

ScopedAStatus Gnss::getExtensionGnssBatching(std::shared_ptr<IGnssBatching>* iGnssBatching) {
    *iGnssBatching = nullptr;
    return ScopedAStatus::fromExceptionCode(EX_UNSUPPORTED_OPERATION);
}

ScopedAStatus Gnss::getExtensionGnssGeofence(std::shared_ptr<IGnssGeofence>* iGnssGeofence) {
    *iGnssGeofence = nullptr;
    return ScopedAStatus::fromExceptionCode(EX_UNSUPPORTED_OPERATION);
}

ScopedAStatus Gnss::getExtensionGnssNavigationMessage(
        std::shared_ptr<IGnssNavigationMessageInterface>* iGnssNavigationMessage) {
    *iGnssNavigationMessage = nullptr;
    return ScopedAStatus::fromExceptionCode(EX_UNSUPPORTED_OPERATION);
}

ScopedAStatus Gnss::getExtensionAGnss(std::shared_ptr<IAGnss>* iAGnss) {
    *iAGnss = nullptr;
    return ScopedAStatus::fromExceptionCode(EX_UNSUPPORTED_OPERATION);
}

ScopedAStatus Gnss::getExtensionAGnssRil(std::shared_ptr<IAGnssRil>* iAGnssRil) {
    *iAGnssRil = nullptr;
    return ScopedAStatus::fromExceptionCode(EX_UNSUPPORTED_OPERATION);
}

ScopedAStatus Gnss::getExtensionGnssDebug(std::shared_ptr<IGnssDebug>* iGnssDebug) {
    *iGnssDebug = nullptr;
    return ScopedAStatus::fromExceptionCode(EX_UNSUPPORTED_OPERATION);
}

ScopedAStatus Gnss::getExtensionGnssVisibilityControl(
        std::shared_ptr<android::hardware::gnss::visibility_control::IGnssVisibilityControl>*
                iGnssVisibilityControl) {
    *iGnssVisibilityControl = nullptr;
    return ScopedAStatus::fromExceptionCode(EX_UNSUPPORTED_OPERATION);
}

ScopedAStatus Gnss::getExtensionGnssAntennaInfo(
        std::shared_ptr<IGnssAntennaInfo>* iGnssAntennaInfo) {
    *iGnssAntennaInfo = nullptr;
    return ScopedAStatus::fromExceptionCode(EX_UNSUPPORTED_OPERATION);
}

ScopedAStatus Gnss::getExtensionMeasurementCorrections(
        std::shared_ptr<
                android::hardware::gnss::measurement_corrections::IMeasurementCorrectionsInterface>*
                iMeasurementCorrections) {
    *iMeasurementCorrections = nullptr;
    return ScopedAStatus::fromExceptionCode(EX_UNSUPPORTED_OPERATION);
}

}  // namespace aidl::android::hardware::gnss
