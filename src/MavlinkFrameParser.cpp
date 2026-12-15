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
    }

    // mavlink_parse_char() records a bad CRC in the channel's internal
    // parse_error counter after the per-call status snapshot has been copied.
    // Inspect that counter here so a CRC rejection is visible immediately,
    // even when no following byte arrives to flush the status snapshot.
    const mavlink_status_t *channelStatus = mavlink_get_channel_status(MAVLINK_COMM_0);
    const uint16_t pendingParseErrors = channelStatus ? channelStatus->parse_error : 0;
    if (status.packet_rx_drop_count > m_status.packet_rx_drop_count ||
        pendingParseErrors > m_status.packet_rx_drop_count) {
        ++m_rejectedFrames;
    }

    m_status = status;
    // Keep the last internal count as the comparison baseline. On the next
    // byte MAVLink copies it into status.packet_rx_drop_count and clears it;
    // this prevents counting the same rejection twice.
    m_status.packet_rx_drop_count = pendingParseErrors;
    return result;
}

void MavlinkFrameParser::reset() {
    // MAVLink C parser receive state is channel-global. Reset the channel
    // used by this wrapper before beginning a new datagram/source session.
    mavlink_reset_channel_status(MAVLINK_COMM_0);
    m_status = {};
}
