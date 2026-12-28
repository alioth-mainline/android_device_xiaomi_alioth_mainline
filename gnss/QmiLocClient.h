/*
 * SPDX-FileCopyrightText: The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

#include <aidl/android/hardware/gnss/GnssLocation.h>
#include <aidl/android/hardware/gnss/IGnssCallback.h>

#include <atomic>
#include <cstdint>
#include <functional>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace aidl::android::hardware::gnss {

struct QmiLocCallbacks {
    std::function<void(const GnssLocation&)> onLocation;
    std::function<void(const std::vector<IGnssCallback::GnssSvInfo>&)> onSvStatus;
    std::function<void(int64_t, const std::string&)> onNmea;
};

class QmiLocClient {
  public:
    QmiLocClient();
    ~QmiLocClient();

    bool open(QmiLocCallbacks callbacks);
    void close();

    bool start(uint32_t minIntervalMs);
    bool stop();

    bool injectTime(int64_t timeMs, int32_t uncertaintyMs);
    bool injectPosition(double latDeg, double lonDeg, float horUncMeters);

  private:
    bool ensureConnectedLocked();
    bool sendQmiRequestLocked(uint16_t msgId, const std::vector<uint8_t>& tlvs);
    void readerLoop();
    void handleControlPacket(const uint8_t* buf, size_t len);
    void handleQmiIndication(uint16_t msgId, const uint8_t* payload, size_t len);
    void parsePositionReport(const uint8_t* payload, size_t len);
    void parseSvInfoReport(const uint8_t* payload, size_t len);
    void parseNmeaReport(const uint8_t* payload, size_t len);

    int sock_ = -1;
    uint32_t locNode_ = 0;
    uint32_t locPort_ = 0;
    uint16_t txnId_ = 1;
    bool initialized_ = false;

    std::atomic<bool> running_{false};
    std::mutex mutex_;
    std::thread readerThread_;
    QmiLocCallbacks callbacks_;
};

}  // namespace aidl::android::hardware::gnss
