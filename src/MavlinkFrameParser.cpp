#include "MavlinkFrameParser.h"

MavlinkFrameParser::Result MavlinkFrameParser::feed(uint8_t byte) {
    Result result;
    mavlink_message_t message{};
    mavlink_status_t status{};

    // mavlink_parse_char() copies parse_error into the returned status and
    // clears it before parsing the current byte. A CRC failure is therefore
    // visible on the channel status immediately after this call, while the
    // returned packet_rx_drop_count may not expose it until a later byte.
    auto *channelStatus = mavlink_get_channel_status(MAVLINK_COMM_0);
    const uint8_t parseErrorsBefore = channelStatus->parse_error;

    if (mavlink_parse_char(MAVLINK_COMM_0, byte, &message, &status)) {
        ++m_validFrames;
        result.complete = true;
        result.version = (message.magic == MAVLINK_STX_MAVLINK1) ? 1 : 2;
        result.messageId = message.msgid;
        result.systemId = message.sysid;
        result.componentId = message.compid;
        result.message = message;
    } else if (channelStatus->parse_error > parseErrorsBefore) {
        ++m_rejectedFrames;
    }

    m_status = status;
    return result;
}

void MavlinkFrameParser::reset() {
    // MAVLink C parser receive state is channel-global. Reset the channel
    // used by this wrapper before beginning a new datagram/source session.
    mavlink_reset_channel_status(MAVLINK_COMM_0);
    m_status = {};
}
