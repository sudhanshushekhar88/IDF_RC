#include "MavlinkFrameParser.h"
#include <cassert>
#include <cstdint>
#include <iostream>
#include <vector>
static std::vector<uint8_t> heartbeat() {
 mavlink_message_t msg{};
 mavlink_msg_heartbeat_pack(42,17,&msg,MAV_TYPE_QUADROTOR,MAV_AUTOPILOT_GENERIC,
  MAV_MODE_FLAG_CUSTOM_MODE_ENABLED,0,MAV_STATE_STANDBY);
 std::vector<uint8_t> bytes(MAVLINK_MAX_PACKET_LEN);
 const auto n=mavlink_msg_to_send_buffer(bytes.data(),&msg);
 bytes.resize(n);
 return bytes;
}
static void feed(MavlinkFrameParser &p,const std::vector<uint8_t>& bytes,unsigned &count) {
 for (auto b:bytes) if (p.feed(b).complete) ++count;
}
int main() {
 MavlinkFrameParser parser;
 const auto valid=heartbeat();
 unsigned complete=0;
 feed(parser,valid,complete);
 assert(complete==1 && parser.validFrames()==1);
 auto corrupt=valid;
 assert(corrupt.size()>8);
 corrupt[corrupt.size()-1]^=0x5a;
 feed(parser,corrupt,complete);
 assert(complete==1);
 feed(parser,valid,complete);
 assert(complete==2 && parser.validFrames()==2);
 std::cout<<"MAVLink CRC smoke tests passed; valid frames="<<parser.validFrames()<<"\n";
 return 0;
}
