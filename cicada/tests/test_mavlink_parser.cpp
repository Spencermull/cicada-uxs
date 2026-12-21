#include "cicada/mavlink_parser.hpp"

#include <gtest/gtest.h>

#include <array>
#include <cstdint>
#include <vector>

namespace
{

// encode a HEARTBEAT as SITL would send it (sysid 1 = Alpha)
std::vector<uint8_t> heartbeatBytes(uint8_t sysid = 1)
{
    mavlink_message_t msg{};
    mavlink_msg_heartbeat_pack(sysid, MAV_COMP_ID_AUTOPILOT1, &msg,
                               MAV_TYPE_QUADROTOR, MAV_AUTOPILOT_ARDUPILOTMEGA,
                               MAV_MODE_FLAG_CUSTOM_MODE_ENABLED, 0, MAV_STATE_STANDBY);
    std::array<uint8_t, MAVLINK_MAX_PACKET_LEN> buf{};
    uint16_t len = mavlink_msg_to_send_buffer(buf.data(), &msg);
    return {buf.begin(), buf.begin() + len};
}

class MavLinkParserTest : public ::testing::Test
{
protected:
    UdpSocket socket{0, ""}; // unused by feed(); the parser needs one to construct
    MavLinkParser parser{socket};
};

} // namespace

TEST_F(MavLinkParserTest, DecodesOneHeartbeat)
{
    auto bytes = heartbeatBytes(1);
    EXPECT_EQ(parser.feed(bytes.data(), bytes.size()), 1u);
    EXPECT_EQ(parser.lastMessage().msgid, static_cast<uint32_t>(MAVLINK_MSG_ID_HEARTBEAT));
    EXPECT_EQ(parser.lastMessage().sysid, 1);
}

TEST_F(MavLinkParserTest, DecodesMessageSplitAcrossReads)
{
    auto bytes = heartbeatBytes();
    std::size_t half = bytes.size() / 2;
    EXPECT_EQ(parser.feed(bytes.data(), half), 0u);
    EXPECT_EQ(parser.feed(bytes.data() + half, bytes.size() - half), 1u);
}

TEST_F(MavLinkParserTest, DecodesSeveralMessagesInOneRead)
{
    auto alpha = heartbeatBytes(1);
    auto bravo = heartbeatBytes(2);
    std::vector<uint8_t> both(alpha);
    both.insert(both.end(), bravo.begin(), bravo.end());

    EXPECT_EQ(parser.feed(both.data(), both.size()), 2u);
    EXPECT_EQ(parser.lastMessage().sysid, 2);
}

TEST_F(MavLinkParserTest, IgnoresGarbageAndResyncs)
{
    std::vector<uint8_t> garbage = {0x00, 0x13, 0x37, 0xFD, 0x42, 0x99};
    EXPECT_EQ(parser.feed(garbage.data(), garbage.size()), 0u);

    auto bytes = heartbeatBytes();
    // the garbage included a frame-start byte (0xFD), so allow one heartbeat
    // to be consumed while resyncing, then the next must decode
    std::size_t decoded = parser.feed(bytes.data(), bytes.size());
    decoded += parser.feed(bytes.data(), bytes.size());
    EXPECT_GE(decoded, 1u);
}

TEST_F(MavLinkParserTest, RejectsCorruptedChecksum)
{
    auto bytes = heartbeatBytes();
    bytes.back() ^= 0xFF; // flip the last CRC byte
    EXPECT_EQ(parser.feed(bytes.data(), bytes.size()), 0u);

    auto good = heartbeatBytes();
    EXPECT_EQ(parser.feed(good.data(), good.size()), 1u);
}

TEST(MavLinkParserIndependence, ParsersDoNotShareState)
{
    UdpSocket s1{0, ""};
    UdpSocket s2{0, ""};
    MavLinkParser alpha{s1};
    MavLinkParser bravo{s2};

    auto bytes = heartbeatBytes();
    std::size_t half = bytes.size() / 2;
    alpha.feed(bytes.data(), half); // alpha is now mid-frame

    // bravo must decode a whole message regardless of alpha's state
    EXPECT_EQ(bravo.feed(bytes.data(), bytes.size()), 1u);
}
