#include "MavlinkFrameParser.h"
#include <cassert>
#include <cstdint>
#include <iostream>
#include <vector>

static std::vector<uint8_t> heartbeat(unsigned version)
{
    constexpr uint8_t channel = MAVLINK_COMM_1;
    mavlink_set_proto_version(channel, version);
    mavlink_message_t msg{};
    mavlink_msg_heartbeat_pack_chan(
        42, 17, channel, &msg, MAV_TYPE_QUADROTOR, MAV_AUTOPILOT_GENERIC,
        MAV_MODE_FLAG_CUSTOM_MODE_ENABLED, 0, MAV_STATE_STANDBY);
    std::vector<uint8_t> bytes(MAVLINK_MAX_PACKET_LEN);
    const auto length = mavlink_msg_to_send_buffer(bytes.data(), &msg);
    bytes.resize(length);
    mavlink_set_proto_version(channel, 2);
    return bytes;
}

static unsigned feed(MavlinkFrameParser &parser, const std::vector<uint8_t> &bytes,
                     uint8_t expectedVersion = 0)
{
    unsigned complete = 0;
    for (const auto byte : bytes) {
        const auto result = parser.feed(byte);
        if (result.complete) {
            ++complete;
            if (expectedVersion)
                assert(result.version == expectedVersion);
            assert(result.systemId == 42);
            assert(result.componentId == 17);
            assert(result.messageId == MAVLINK_MSG_ID_HEARTBEAT);
        }
    }
    return complete;
}

int main()
{
    MavlinkFrameParser parser;
    const auto v1 = heartbeat(1);
    const auto v2 = heartbeat(2);

    assert(v1.size() < v2.size());
    assert(feed(parser, v1, 1) == 1);
    assert(feed(parser, v2, 2) == 1);
    assert(parser.validFrames() == 2);

    auto corrupt = v2;
    assert(corrupt.size() > 8);
    corrupt[corrupt.size() - 1] ^= 0x5a; // corrupt checksum byte
    assert(feed(parser, corrupt) == 0);

    // Parser must recover and accept a valid frame after the bad-CRC packet.
    assert(feed(parser, v2, 2) == 1);
    assert(parser.validFrames() == 3);

    std::cout << "MAVLink v1/v2 CRC tests passed; valid frames="
              << parser.validFrames() << "\n";
    return 0;
}
