#include "MavlinkFrameParser.h"

MavlinkFrameParser::Result MavlinkFrameParser::feed(uint8_t byte) {
    Result result;
    mavlink_message_t message{};
    mavlink_status_t status{};

    if (mavlink_parse_char(MAVLINK_COMM_0, byte, &message, &status)) {
        ++m_validFrames;
        result.complete = true;
        result.version = (message.magic == MAVLINK_STX_MAVLINK1) ? 1 : 2;
        result.messageId = message.msgid;
        result.systemId = message.sysid;
        result.componentId = message.compid;
        result.message = message;
    } else if (status.parse_state == MAVLINK_PARSE_STATE_IDLE &&
               status.packet_rx_drop_count > m_status.packet_rx_drop_count) {
        ++m_rejectedFrames;
    }

    m_status = status;
    return result;
}
