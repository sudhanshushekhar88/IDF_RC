#pragma once

#include <cstdint>
#include "common/mavlink.h"

class MavlinkFrameParser {
public:
    struct Result {
        bool complete = false;
        uint8_t version = 0;
        uint32_t messageId = 0;
        uint8_t systemId = 0;
        uint8_t componentId = 0;
        mavlink_message_t message{};
    };

    Result feed(uint8_t byte);

    // Abandons an incomplete frame while preserving diagnostic counters.
    void reset();

    uint64_t validFrames() const { return m_validFrames; }
    uint64_t rejectedFrames() const { return m_rejectedFrames; }

private:
    mavlink_status_t m_status{};
    uint64_t m_validFrames = 0;
    uint64_t m_rejectedFrames = 0;
};
