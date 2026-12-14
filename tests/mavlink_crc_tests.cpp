#include "MavlinkFrameParser.h"

#include <cstdint>
#include <iostream>
#include <limits>
#include <vector>

namespace {
int failures = 0;

#define CHECK(condition)                                                   \
    do {                                                                    \
        if (!(condition)) {                                                 \
            std::cerr << __FILE__ << ":" << __LINE__                       \
                      << ": CHECK failed: " #condition << "\n";            \
            ++failures;                                                     \
        }                                                                   \
    } while (false)

std::vector<uint8_t> heartbeat(unsigned version) {
    constexpr uint8_t channel = MAVLINK_COMM_1;
    mavlink_set_proto_version(channel, version);

    mavlink_message_t message{};
    mavlink_msg_heartbeat_pack_chan(
        42, 17, channel, &message, MAV_TYPE_QUADROTOR,
        MAV_AUTOPILOT_GENERIC, MAV_MODE_FLAG_CUSTOM_MODE_ENABLED,
        0, MAV_STATE_STANDBY);

    std::vector<uint8_t> bytes(MAVLINK_MAX_PACKET_LEN);
    const auto length = mavlink_msg_to_send_buffer(bytes.data(), &message);
    bytes.resize(length);
    mavlink_set_proto_version(channel, 2);
    return bytes;
}

std::vector<uint8_t> systemTimeFrame() {
    constexpr uint8_t channel = MAVLINK_COMM_1;
    mavlink_set_proto_version(channel, 2);

    mavlink_message_t message{};
    mavlink_msg_system_time_pack_chan(
        42, 17, channel, &message, 1700000000000000ULL, 123456U);

    std::vector<uint8_t> bytes(MAVLINK_MAX_PACKET_LEN);
    const auto length = mavlink_msg_to_send_buffer(bytes.data(), &message);
    bytes.resize(length);
    return bytes;
}

unsigned feed(MavlinkFrameParser &parser,
              const std::vector<uint8_t> &bytes,
              uint8_t expectedVersion = 0,
              uint32_t expectedMessageId =
                  std::numeric_limits<uint32_t>::max()) {
    unsigned complete = 0;
    for (const auto byte : bytes) {
        const auto result = parser.feed(byte);
        if (!result.complete)
            continue;

        ++complete;
        if (expectedVersion != 0)
            CHECK(result.version == expectedVersion);
        if (expectedMessageId != std::numeric_limits<uint32_t>::max())
            CHECK(result.messageId == expectedMessageId);
    }
    return complete;
}

void testValidV1AndV2() {
    MavlinkFrameParser parser;
    const auto v1 = heartbeat(1);
    const auto v2 = heartbeat(2);

    CHECK(!v1.empty());
    CHECK(!v2.empty());
    CHECK(v1.size() < v2.size());
    CHECK(feed(parser, v1, 1, MAVLINK_MSG_ID_HEARTBEAT) == 1);
    CHECK(feed(parser, v2, 2, MAVLINK_MSG_ID_HEARTBEAT) == 1);
    CHECK(parser.validFrames() == 2);
}

void testMixedV1V2Frames() {
    MavlinkFrameParser parser;
    const auto v1 = heartbeat(1);
    const auto v2 = heartbeat(2);

    std::vector<uint8_t> stream;
    stream.insert(stream.end(), v1.begin(), v1.end());
    stream.insert(stream.end(), v2.begin(), v2.end());
    stream.insert(stream.end(), v1.begin(), v1.end());
    stream.insert(stream.end(), v2.begin(), v2.end());

    CHECK(feed(parser, stream) == 4);
    CHECK(parser.validFrames() == 4);
}

void testCorruptedChecksumIsRejectedAndRecoveryWorks() {
    MavlinkFrameParser parser;
    const auto valid = heartbeat(2);
    auto corrupt = valid;

    CHECK(corrupt.size() > 8);
    corrupt[corrupt.size() - 1] ^= 0x5a;

    CHECK(feed(parser, corrupt) == 0);
    CHECK(parser.validFrames() == 0);
    CHECK(parser.rejectedFrames() >= 1);

    CHECK(feed(parser, valid, 2, MAVLINK_MSG_ID_HEARTBEAT) == 1);
    CHECK(parser.validFrames() == 1);
}

void testSplitFrameAcrossFeedSequences() {
    MavlinkFrameParser parser;
    const auto valid = heartbeat(2);
    const auto split = valid.size() / 2;

    std::vector<uint8_t> first(valid.begin(),
                               valid.begin() + static_cast<std::ptrdiff_t>(split));
    std::vector<uint8_t> second(valid.begin() + static_cast<std::ptrdiff_t>(split),
                                valid.end());

    CHECK(feed(parser, first) == 0);
    CHECK(feed(parser, second, 2, MAVLINK_MSG_ID_HEARTBEAT) == 1);
    CHECK(parser.validFrames() == 1);
}

void testTruncatedFrameResetAndRecovery() {
    MavlinkFrameParser parser;
    const auto valid = heartbeat(2);
    std::vector<uint8_t> truncated(
        valid.begin(),
        valid.begin() + static_cast<std::ptrdiff_t>(valid.size() / 2));

    CHECK(feed(parser, truncated) == 0);
    parser.reset();
    CHECK(feed(parser, valid, 2, MAVLINK_MSG_ID_HEARTBEAT) == 1);
    CHECK(parser.validFrames() == 1);
}

void testGarbageBetweenFrames() {
    MavlinkFrameParser parser;
    const auto valid = heartbeat(2);
    const std::vector<uint8_t> garbage{
        0x00, 0x7f, 0x55, 0xaa, 0x13, 0x24, 0x00, 0x42
    };

    CHECK(feed(parser, valid) == 1);
    CHECK(feed(parser, garbage) == 0);
    CHECK(feed(parser, valid) == 1);
    CHECK(parser.validFrames() == 2);
}

void testValidUnhandledCommonMessageIsParsed() {
    MavlinkFrameParser parser;
    const auto frame = systemTimeFrame();

    // SYSTEM_TIME is valid common-dialect traffic but has no TelemetryClient
    // decoder case. This verifies framing only, not decoder behaviour.
    CHECK(feed(parser, frame, 2, MAVLINK_MSG_ID_SYSTEM_TIME) == 1);
    CHECK(parser.validFrames() == 1);
}
} // namespace

int main() {
    testValidV1AndV2();
    testMixedV1V2Frames();
    testCorruptedChecksumIsRejectedAndRecoveryWorks();
    testSplitFrameAcrossFeedSequences();
    testTruncatedFrameResetAndRecovery();
    testGarbageBetweenFrames();
    testValidUnhandledCommonMessageIsParsed();

    if (failures != 0) {
        std::cerr << failures << " test check(s) failed.\n";
        return 1;
    }

    std::cout << "MAVLink parser tests passed.\n";
    return 0;
}
