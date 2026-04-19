#include "rtc_mem.h"

#include <Arduino.h>
#include <stddef.h>

#include "types.h"

namespace {

constexpr uint32_t RTC_MAGIC = 0xB0B0CAFE;

struct RtcData {
    uint32_t magic;
    uint8_t  lastState;
    uint8_t  pad[3];
    uint32_t crc;
};

RtcData rtcData;

uint32_t calcCrc(const RtcData& d) {
    uint32_t crc = 0x1234;
    const uint8_t* p = reinterpret_cast<const uint8_t*>(&d);
    for (size_t i = 0; i < offsetof(RtcData, crc); ++i) {
        crc = (crc * 31u) ^ p[i];
    }
    return crc;
}

}  // namespace

bool loadRtc() {
    if (!ESP.rtcUserMemoryRead(0, reinterpret_cast<uint32_t*>(&rtcData), sizeof(rtcData))) {
        rtcData.lastState = STATE_UNKNOWN;
        return false;
    }
    if (rtcData.magic != RTC_MAGIC || rtcData.crc != calcCrc(rtcData)) {
        rtcData.lastState = STATE_UNKNOWN;
        return false;
    }
    return true;
}

void saveRtc(uint8_t state) {
    rtcData.magic     = RTC_MAGIC;
    rtcData.lastState = state;
    rtcData.pad[0] = rtcData.pad[1] = rtcData.pad[2] = 0;
    rtcData.crc       = calcCrc(rtcData);
    ESP.rtcUserMemoryWrite(0, reinterpret_cast<uint32_t*>(&rtcData), sizeof(rtcData));
}

uint8_t rtcLastState() {
    return rtcData.lastState;
}
