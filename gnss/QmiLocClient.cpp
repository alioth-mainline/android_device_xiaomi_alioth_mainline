/*
 * SPDX-FileCopyrightText: The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */

#define LOG_TAG "QmiLocClient"

#include "QmiLocClient.h"

#include <android-base/logging.h>
#include <errno.h>
#include <linux/qrtr.h>
#include <poll.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>

#include <chrono>
#include <cmath>
#include <cstring>

namespace aidl::android::hardware::gnss {

namespace {

constexpr uint32_t kQmiLocServiceId = 16;
constexpr uint8_t kQmiLocSessionId = 1;

constexpr uint8_t kQmiFlagRequest = 0x00;
constexpr uint8_t kQmiFlagIndication = 0x04;

// QMI LOC Message IDs (from libqmi qmi-service-loc.json)
constexpr uint16_t kMsgRegEvents = 0x0021;
constexpr uint16_t kMsgStart = 0x0022;
constexpr uint16_t kMsgStop = 0x0023;
constexpr uint16_t kMsgIndPositionReport = 0x0024;
constexpr uint16_t kMsgIndGnssSvInfo = 0x0025;
constexpr uint16_t kMsgIndNmea = 0x0026;
constexpr uint16_t kMsgInjectUtcTime = 0x0038;
constexpr uint16_t kMsgInjectPosition = 0x0039;
constexpr uint16_t kMsgSetEngineLock = 0x003A;
constexpr uint16_t kMsgSetOperationMode = 0x004A;

// QMI LOC Enum Values (from libqmi qmi-enums-loc.h / qmi-flags64-loc.h)
constexpr uint64_t kEventMaskPositionReport = 1ULL << 0;
constexpr uint64_t kEventMaskGnssSvInfo = 1ULL << 1;
constexpr uint64_t kEventMaskNmea = 1ULL << 2;

constexpr uint32_t kLockTypeNone = 1;
constexpr uint32_t kOperationModeStandalone = 4;
constexpr uint32_t kIntermediateReportDisable = 2;
constexpr uint32_t kSessionStatusSuccess = 0;

constexpr uint32_t kSvValidSystem = 1U << 0;
constexpr uint32_t kSvValidId = 1U << 1;
constexpr uint32_t kSvValidProcessStatus = 1U << 3;
constexpr uint32_t kSvValidNavData = 1U << 4;
constexpr uint32_t kSvValidElevation = 1U << 5;
constexpr uint32_t kSvValidAzimuth = 1U << 6;
constexpr uint32_t kSvValidSnr = 1U << 7;

constexpr uint32_t kSvStatusTracking = 2;

template <typename T>
void appendLe(std::vector<uint8_t>& out, T val) {
    const auto* p = reinterpret_cast<const uint8_t*>(&val);
    out.insert(out.end(), p, p + sizeof(T));
}

template <typename T>
void appendTlv(std::vector<uint8_t>& out, uint8_t type, T val) {
    out.push_back(type);
    appendLe<uint16_t>(out, static_cast<uint16_t>(sizeof(T)));
    appendLe<T>(out, val);
}

template <typename T>
bool readLe(const uint8_t* data, size_t len, T* out) {
    if (len < sizeof(T)) return false;
    std::memcpy(out, data, sizeof(T));
    return true;
}

int64_t currentUtcMillis() {
    struct timespec ts {};
    clock_gettime(CLOCK_REALTIME, &ts);
    return static_cast<int64_t>(ts.tv_sec) * 1000LL + ts.tv_nsec / 1000000LL;
}

int64_t currentBoottimeNanos() {
    struct timespec ts {};
    clock_gettime(CLOCK_BOOTTIME, &ts);
    return static_cast<int64_t>(ts.tv_sec) * 1000000000LL + ts.tv_nsec;
}

GnssConstellationType mapQmiSystem(uint32_t sys, uint16_t rawSvid, int32_t* outSvid) {
    switch (sys) {
        case 1:  // QMI_LOC_SYSTEM_GPS
            *outSvid = static_cast<int32_t>(rawSvid);
            return GnssConstellationType::GPS;
        case 2:  // QMI_LOC_SYSTEM_GALILEO (QMI uses 301..336)
            *outSvid = (rawSvid >= 301) ? static_cast<int32_t>(rawSvid - 300)
                                        : static_cast<int32_t>(rawSvid);
            return GnssConstellationType::GALILEO;
        case 3:  // QMI_LOC_SYSTEM_SBAS
            *outSvid = static_cast<int32_t>(rawSvid);
            return GnssConstellationType::SBAS;
        case 4:  // QMI_LOC_SYSTEM_COMPASS / BEIDOU (QMI uses 201..263)
            *outSvid = (rawSvid >= 201) ? static_cast<int32_t>(rawSvid - 200)
                                        : static_cast<int32_t>(rawSvid);
            return GnssConstellationType::BEIDOU;
        case 5:  // QMI_LOC_SYSTEM_GLONASS (QMI uses 65..96)
            *outSvid = (rawSvid >= 65) ? static_cast<int32_t>(rawSvid - 64)
                                       : static_cast<int32_t>(rawSvid);
            return GnssConstellationType::GLONASS;
        default:
            *outSvid = static_cast<int32_t>(rawSvid);
            return GnssConstellationType::UNKNOWN;
    }
}

}  // namespace

QmiLocClient::QmiLocClient() = default;

QmiLocClient::~QmiLocClient() {
    close();
}

bool QmiLocClient::open(QmiLocCallbacks callbacks) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (sock_ >= 0) {
        callbacks_ = std::move(callbacks);
        return true;
    }

    int fd = socket(AF_QIPCRTR, SOCK_DGRAM | SOCK_CLOEXEC, 0);
    if (fd < 0) {
        PLOG(ERROR) << "Failed to open AF_QIPCRTR socket";
        return false;
    }

    // Send NEW_LOOKUP for QMI LOC service (16) so the kernel notifies us
    // immediately if already up, or whenever SDX55M finishes booting.
    struct sockaddr_qrtr self {};
    socklen_t sl = sizeof(self);
    if (getsockname(fd, reinterpret_cast<struct sockaddr*>(&self), &sl) == 0) {
        struct qrtr_ctrl_pkt pkt {};
        pkt.cmd = QRTR_TYPE_NEW_LOOKUP;
        pkt.server.service = kQmiLocServiceId;
        pkt.server.instance = 0;

        struct sockaddr_qrtr ctrl {};
        ctrl.sq_family = AF_QIPCRTR;
        ctrl.sq_node = self.sq_node;
        ctrl.sq_port = QRTR_PORT_CTRL;
        if (sendto(fd, &pkt, sizeof(pkt), 0, reinterpret_cast<struct sockaddr*>(&ctrl),
                   sizeof(ctrl)) < 0) {
            PLOG(WARNING) << "Failed to send QRTR_TYPE_NEW_LOOKUP for QMI LOC";
        }
    }

    sock_ = fd;
    callbacks_ = std::move(callbacks);
    running_ = true;
    readerThread_ = std::thread(&QmiLocClient::readerLoop, this);
    LOG(INFO) << "Opened QRTR socket for QMI LOC service " << kQmiLocServiceId;
    return true;
}

void QmiLocClient::close() {
    running_ = false;
    if (readerThread_.joinable()) {
        readerThread_.join();
    }
    std::lock_guard<std::mutex> lock(mutex_);
    if (sock_ >= 0) {
        ::close(sock_);
        sock_ = -1;
    }
    locNode_ = 0;
    locPort_ = 0;
    initialized_ = false;
}

bool QmiLocClient::ensureConnectedLocked() {
    if (sock_ < 0) return false;
    if (locNode_ == 0 || locPort_ == 0) {
        LOG(WARNING) << "QMI LOC service not yet discovered on QRTR";
        return false;
    }
    if (!initialized_) {
        // Unlock SDX55M GNSS engine (clears QMI protocol error 46 GeneralError)
        std::vector<uint8_t> lockTlvs;
        appendTlv<uint32_t>(lockTlvs, 0x01, kLockTypeNone);
        sendQmiRequestLocked(kMsgSetEngineLock, lockTlvs);

        // Configure standalone GNSS operation mode
        std::vector<uint8_t> modeTlvs;
        appendTlv<uint32_t>(modeTlvs, 0x01, kOperationModeStandalone);
        sendQmiRequestLocked(kMsgSetOperationMode, modeTlvs);

        // Register for position, satellite info, and NMEA indications
        std::vector<uint8_t> regTlvs;
        const uint64_t mask =
                kEventMaskPositionReport | kEventMaskGnssSvInfo | kEventMaskNmea;
        appendTlv<uint64_t>(regTlvs, 0x01, mask);
        if (!sendQmiRequestLocked(kMsgRegEvents, regTlvs)) {
            return false;
        }
        // Allow SDX55M QMI LOC to apply engine-lock and operation-mode before START
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        initialized_ = true;
        LOG(INFO) << "Initialized QMI LOC on QRTR node=" << locNode_ << " port=" << locPort_;
    }
    return true;
}

bool QmiLocClient::sendQmiRequestLocked(uint16_t msgId, const std::vector<uint8_t>& tlvs) {
    if (sock_ < 0 || locNode_ == 0 || locPort_ == 0) return false;

    std::vector<uint8_t> frame;
    frame.reserve(7 + tlvs.size());
    frame.push_back(kQmiFlagRequest);
    appendLe<uint16_t>(frame, txnId_++);
    appendLe<uint16_t>(frame, msgId);
    appendLe<uint16_t>(frame, static_cast<uint16_t>(tlvs.size()));
    frame.insert(frame.end(), tlvs.begin(), tlvs.end());

    struct sockaddr_qrtr dst {};
    dst.sq_family = AF_QIPCRTR;
    dst.sq_node = locNode_;
    dst.sq_port = locPort_;

    ssize_t rc = sendto(sock_, frame.data(), frame.size(), 0,
                        reinterpret_cast<struct sockaddr*>(&dst), sizeof(dst));
    if (rc < 0) {
        PLOG(ERROR) << "Failed to send QMI LOC msg 0x" << std::hex << msgId;
        return false;
    }
    return true;
}

bool QmiLocClient::start(uint32_t minIntervalMs) {
    // Wait briefly if QRTR NEW_LOOKUP response is still in flight
    for (int i = 0; i < 10; ++i) {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            if (locNode_ != 0 && locPort_ != 0) break;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }

    std::lock_guard<std::mutex> lock(mutex_);
    if (!ensureConnectedLocked()) return false;

    std::vector<uint8_t> tlvs;
    appendTlv<uint8_t>(tlvs, 0x01, kQmiLocSessionId);
    appendTlv<uint32_t>(tlvs, 0x12, kIntermediateReportDisable);
    appendTlv<uint32_t>(tlvs, 0x13, minIntervalMs > 0 ? minIntervalMs : 1000);

    bool ok = sendQmiRequestLocked(kMsgStart, tlvs);
    if (ok) {
        LOG(INFO) << "Started QMI LOC tracking (minIntervalMs=" << minIntervalMs << ")";
    }
    return ok;
}

bool QmiLocClient::stop() {
    std::lock_guard<std::mutex> lock(mutex_);
    if (sock_ < 0 || locNode_ == 0 || locPort_ == 0) return true;

    std::vector<uint8_t> tlvs;
    appendTlv<uint8_t>(tlvs, 0x01, kQmiLocSessionId);
    bool ok = sendQmiRequestLocked(kMsgStop, tlvs);
    if (ok) {
        LOG(INFO) << "Stopped QMI LOC tracking";
    }
    return ok;
}

bool QmiLocClient::injectTime(int64_t timeMs, int32_t uncertaintyMs) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (!ensureConnectedLocked()) return false;

    std::vector<uint8_t> tlvs;
    appendTlv<uint64_t>(tlvs, 0x01, static_cast<uint64_t>(timeMs));
    appendTlv<uint32_t>(tlvs, 0x02, static_cast<uint32_t>(uncertaintyMs > 0 ? uncertaintyMs : 100));
    return sendQmiRequestLocked(kMsgInjectUtcTime, tlvs);
}

bool QmiLocClient::injectPosition(double latDeg, double lonDeg, float horUncMeters) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (!ensureConnectedLocked()) return false;

    std::vector<uint8_t> tlvs;
    appendTlv<double>(tlvs, 0x10, latDeg);
    appendTlv<double>(tlvs, 0x11, lonDeg);
    if (horUncMeters > 0.0f) {
        appendTlv<float>(tlvs, 0x12, horUncMeters);
    }
    return sendQmiRequestLocked(kMsgInjectPosition, tlvs);
}

void QmiLocClient::readerLoop() {
    std::vector<uint8_t> buf(8192);
    while (running_) {
        int fd;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            fd = sock_;
        }
        if (fd < 0) break;

        struct pollfd pfd {
            .fd = fd,
            .events = POLLIN,
            .revents = 0,
        };
        int ret = poll(&pfd, 1, 200);
        if (ret <= 0) continue;

        struct sockaddr_qrtr src {};
        socklen_t sl = sizeof(src);
        ssize_t len = recvfrom(fd, buf.data(), buf.size(), 0,
                               reinterpret_cast<struct sockaddr*>(&src), &sl);
        if (len <= 0) continue;

        if (src.sq_port == QRTR_PORT_CTRL) {
            handleControlPacket(buf.data(), static_cast<size_t>(len));
            continue;
        }

        if (len < 7) continue;
        const uint8_t flags = buf[0];
        uint16_t msgId = 0;
        uint16_t msgLen = 0;
        readLe(buf.data() + 3, 2, &msgId);
        readLe(buf.data() + 5, 2, &msgLen);

        if (static_cast<size_t>(len) < 7 + msgLen) continue;
        if (flags == kQmiFlagIndication) {
            handleQmiIndication(msgId, buf.data() + 7, msgLen);
        }
    }
}

void QmiLocClient::handleControlPacket(const uint8_t* buf, size_t len) {
    if (len < sizeof(struct qrtr_ctrl_pkt)) return;
    struct qrtr_ctrl_pkt pkt {};
    std::memcpy(&pkt, buf, sizeof(pkt));

    if (pkt.cmd == QRTR_TYPE_NEW_SERVER && pkt.server.service == kQmiLocServiceId &&
        pkt.server.node != 0 && pkt.server.port != 0) {
        std::lock_guard<std::mutex> lock(mutex_);
        locNode_ = pkt.server.node;
        locPort_ = pkt.server.port;
        initialized_ = false;
        LOG(INFO) << "Discovered QMI LOC server at QRTR node=" << locNode_ << " port=" << locPort_;
    } else if (pkt.cmd == QRTR_TYPE_DEL_SERVER && pkt.server.service == kQmiLocServiceId) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (locNode_ == pkt.server.node && locPort_ == pkt.server.port) {
            LOG(WARNING) << "QMI LOC server removed from QRTR";
            locNode_ = 0;
            locPort_ = 0;
            initialized_ = false;
        }
    }
}

void QmiLocClient::handleQmiIndication(uint16_t msgId, const uint8_t* payload, size_t len) {
    switch (msgId) {
        case kMsgIndPositionReport:
            parsePositionReport(payload, len);
            break;
        case kMsgIndGnssSvInfo:
            parseSvInfoReport(payload, len);
            break;
        case kMsgIndNmea:
            parseNmeaReport(payload, len);
            break;
        default:
            break;
    }
}

void QmiLocClient::parsePositionReport(const uint8_t* payload, size_t len) {
    uint32_t sessionStatus = 0xFFFFFFFF;
    bool hasLat = false;
    bool hasLon = false;
    GnssLocation loc{};
    loc.timestampMillis = currentUtcMillis();
    loc.elapsedRealtime.flags = ElapsedRealtime::HAS_TIMESTAMP_NS;
    loc.elapsedRealtime.timestampNs = currentBoottimeNanos();

    size_t off = 0;
    while (off + 3 <= len) {
        uint8_t type = payload[off];
        uint16_t tlvLen = 0;
        readLe(payload + off + 1, 2, &tlvLen);
        off += 3;
        if (off + tlvLen > len) break;
        const uint8_t* val = payload + off;
        off += tlvLen;

        switch (type) {
            case 0x01:
                readLe(val, tlvLen, &sessionStatus);
                break;
            case 0x10:
                if (readLe(val, tlvLen, &loc.latitudeDegrees)) hasLat = true;
                break;
            case 0x11:
                if (readLe(val, tlvLen, &loc.longitudeDegrees)) hasLon = true;
                break;
            case 0x12: {
                float v = 0.0f;
                if (readLe(val, tlvLen, &v) && std::isfinite(v) && v >= 0.0f) {
                    loc.horizontalAccuracyMeters = v;
                    loc.gnssLocationFlags |= GnssLocation::HAS_HORIZONTAL_ACCURACY;
                }
                break;
            }
            case 0x18: {
                float v = 0.0f;
                if (readLe(val, tlvLen, &v) && std::isfinite(v) && v >= 0.0f) {
                    loc.speedMetersPerSec = v;
                    loc.gnssLocationFlags |= GnssLocation::HAS_SPEED;
                }
                break;
            }
            case 0x19: {
                float v = 0.0f;
                if (readLe(val, tlvLen, &v) && std::isfinite(v) && v >= 0.0f) {
                    loc.speedAccuracyMetersPerSecond = v;
                    loc.gnssLocationFlags |= GnssLocation::HAS_SPEED_ACCURACY;
                }
                break;
            }
            case 0x1A: {
                float v = 0.0f;
                if (readLe(val, tlvLen, &v) && std::isfinite(v)) {
                    loc.altitudeMeters = v;
                    loc.gnssLocationFlags |= GnssLocation::HAS_ALTITUDE;
                }
                break;
            }
            case 0x1C: {
                float v = 0.0f;
                if (readLe(val, tlvLen, &v) && std::isfinite(v) && v >= 0.0f) {
                    loc.verticalAccuracyMeters = v;
                    loc.gnssLocationFlags |= GnssLocation::HAS_VERTICAL_ACCURACY;
                }
                break;
            }
            case 0x20: {
                float v = 0.0f;
                if (readLe(val, tlvLen, &v) && std::isfinite(v)) {
                    loc.bearingDegrees = v;
                    loc.gnssLocationFlags |= GnssLocation::HAS_BEARING;
                }
                break;
            }
            case 0x21: {
                float v = 0.0f;
                if (readLe(val, tlvLen, &v) && std::isfinite(v) && v >= 0.0f) {
                    loc.bearingAccuracyDegrees = v;
                    loc.gnssLocationFlags |= GnssLocation::HAS_BEARING_ACCURACY;
                }
                break;
            }
            case 0x25: {
                uint64_t utcMs = 0;
                if (readLe(val, tlvLen, &utcMs) && utcMs > 0) {
                    loc.timestampMillis = static_cast<int64_t>(utcMs);
                }
                break;
            }
            default:
                break;
        }
    }

    if (sessionStatus != kSessionStatusSuccess || !hasLat || !hasLon) {
        return;
    }

    loc.gnssLocationFlags |= GnssLocation::HAS_LAT_LONG;
    if (callbacks_.onLocation) {
        callbacks_.onLocation(loc);
    }
}

void QmiLocClient::parseSvInfoReport(const uint8_t* payload, size_t len) {
    // Each QMI LOC SV element is 28 bytes packed:
    // validInfo(u32) + system(u32) + svId(u16) + health(u8) + status(u32) +
    // navData(u8) + elevation(f32) + azimuth(f32) + snr(f32) = 28 bytes
    constexpr size_t kSvElementSize = 28;
    std::vector<IGnssCallback::GnssSvInfo> svList;

    size_t off = 0;
    while (off + 3 <= len) {
        uint8_t type = payload[off];
        uint16_t tlvLen = 0;
        readLe(payload + off + 1, 2, &tlvLen);
        off += 3;
        if (off + tlvLen > len) break;
        const uint8_t* val = payload + off;
        off += tlvLen;

        if (type != 0x10 || tlvLen < 1) continue;
        uint8_t count = val[0];
        size_t pos = 1;
        for (uint8_t i = 0; i < count && pos + kSvElementSize <= tlvLen; ++i) {
            uint32_t validInfo = 0;
            uint32_t system = 0;
            uint16_t rawSvid = 0;
            uint32_t status = 0;
            uint8_t navData = 0;
            float elev = 0.0f;
            float azim = 0.0f;
            float snr = 0.0f;

            readLe(val + pos + 0, 4, &validInfo);
            readLe(val + pos + 4, 4, &system);
            readLe(val + pos + 8, 2, &rawSvid);
            // val[pos + 10] = health (u8)
            readLe(val + pos + 11, 4, &status);
            navData = val[pos + 15];
            readLe(val + pos + 16, 4, &elev);
            readLe(val + pos + 20, 4, &azim);
            readLe(val + pos + 24, 4, &snr);
            pos += kSvElementSize;

            if (!(validInfo & kSvValidSystem) || !(validInfo & kSvValidId)) continue;

            IGnssCallback::GnssSvInfo info{};
            info.constellation = mapQmiSystem(system, rawSvid, &info.svid);
            if (validInfo & kSvValidSnr && std::isfinite(snr) && snr > 0.0f) {
                info.cN0Dbhz = snr;
                info.basebandCN0DbHz = snr;
            }
            if (validInfo & kSvValidElevation && std::isfinite(elev)) {
                info.elevationDegrees = elev;
            }
            if (validInfo & kSvValidAzimuth && std::isfinite(azim)) {
                info.azimuthDegrees = azim;
            }
            if (validInfo & kSvValidProcessStatus && status == kSvStatusTracking) {
                info.svFlag |= static_cast<int32_t>(IGnssCallback::GnssSvFlags::USED_IN_FIX);
            }
            if (validInfo & kSvValidNavData) {
                if (navData == 0) {
                    info.svFlag |=
                            static_cast<int32_t>(IGnssCallback::GnssSvFlags::HAS_EPHEMERIS_DATA);
                } else if (navData == 1) {
                    info.svFlag |=
                            static_cast<int32_t>(IGnssCallback::GnssSvFlags::HAS_ALMANAC_DATA);
                }
            }
            svList.push_back(info);
        }
    }

    if (callbacks_.onSvStatus) {
        callbacks_.onSvStatus(svList);
    }
}

void QmiLocClient::parseNmeaReport(const uint8_t* payload, size_t len) {
    size_t off = 0;
    while (off + 3 <= len) {
        uint8_t type = payload[off];
        uint16_t tlvLen = 0;
        readLe(payload + off + 1, 2, &tlvLen);
        off += 3;
        if (off + tlvLen > len) break;
        const uint8_t* val = payload + off;
        off += tlvLen;

        if (type == 0x01 && tlvLen > 0) {
            std::string nmea(reinterpret_cast<const char*>(val), tlvLen);
            while (!nmea.empty() && nmea.back() == '\0') {
                nmea.pop_back();
            }
            if (!nmea.empty() && callbacks_.onNmea) {
                callbacks_.onNmea(currentUtcMillis(), nmea);
            }
        }
    }
}

}  // namespace aidl::android::hardware::gnss
