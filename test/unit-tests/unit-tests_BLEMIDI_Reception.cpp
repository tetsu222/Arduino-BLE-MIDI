#include <gtest/gtest.h>

#include "mocks/test-mocks_BleClass.h"

BEGIN_BLEMIDI_NAMESPACE

namespace {

using test_mocks::bleState;
using test_mocks::BleClassMock;
using test_mocks::resetBleState;

typedef BLEMIDI_Transport<BleClassMock<DefaultSettings>> Transport;

class BLEMIDI_Reception : public ::testing::Test
{
protected:
    void SetUp() override
    {
        resetBleState();
    }

    // Feeds a BLE packet to the transport and returns the MIDI bytes it decoded.
    std::vector<uint8_t> receive(std::vector<uint8_t> packet)
    {
        Transport transport("device");
        transport.receive(packet.data(), packet.size());
        return bleState().decoded;
    }
};

TEST_F(BLEMIDI_Reception, singleChannelVoiceMessage)
{
    EXPECT_EQ(std::vector<uint8_t>({0x9b, 0x0c, 0x64}),
              receive({0x80, 0x80, 0x9b, 0x0c, 0x64}));
}

TEST_F(BLEMIDI_Reception, twoByteChannelVoiceMessage)
{
    // Program change and channel pressure only carry one data byte
    EXPECT_EQ(std::vector<uint8_t>({0xc0, 0x05}), receive({0x80, 0x80, 0xc0, 0x05}));
    resetBleState();
    EXPECT_EQ(std::vector<uint8_t>({0xd0, 0x40}), receive({0x80, 0x80, 0xd0, 0x40}));
}

TEST_F(BLEMIDI_Reception, twoFullMessagesEachWithTheirOwnTimestamp)
{
    EXPECT_EQ(std::vector<uint8_t>({0x90, 0x40, 0x7f, 0x80, 0x40, 0x00}),
              receive({0x80, 0x81, 0x90, 0x40, 0x7f, 0x82, 0x80, 0x40, 0x00}));
}

TEST_F(BLEMIDI_Reception, runningStatusWithoutTimestampIsKeptCompact)
{
    // Note on, followed by two running status note on's (no status byte)
    EXPECT_EQ(std::vector<uint8_t>({0x90, 0x40, 0x7f, 0x41, 0x7f, 0x42, 0x7f}),
              receive({0x80, 0x81, 0x90, 0x40, 0x7f, 0x41, 0x7f, 0x42, 0x7f}));
}

TEST_F(BLEMIDI_Reception, runningStatusInterruptedByATimestampGetsItsStatusBack)
{
    // A running status message preceded by a timestamp byte: the status byte is
    // re-inserted because the parser cannot rely on the previous one anymore.
    EXPECT_EQ(std::vector<uint8_t>({0x90, 0x40, 0x7f, 0x90, 0x41, 0x7f}),
              receive({0x80, 0x81, 0x90, 0x40, 0x7f, 0x82, 0x41, 0x7f}));
}

TEST_F(BLEMIDI_Reception, packetWithoutAStatusByteIsIgnored)
{
    // A packet that starts with a data byte (and is not a SysEx continuation)
    // cannot be parsed: nothing is decoded.
    EXPECT_TRUE(receive({0x80, 0x81, 0x40, 0x7f}).empty());
}

TEST_F(BLEMIDI_Reception, systemRealTimeMessage)
{
    EXPECT_EQ(std::vector<uint8_t>({0xf8}), receive({0x80, 0x80, 0xf8}));
}

TEST_F(BLEMIDI_Reception, completeSysExInASinglePacket)
{
    EXPECT_EQ(std::vector<uint8_t>({0xf0, 0x01, 0x02, 0x03, 0xf7}),
              receive({0x80, 0x81, 0xf0, 0x01, 0x02, 0x03, 0x81, 0xf7}));
}

TEST_F(BLEMIDI_Reception, sysExSpreadOverThreePackets)
{
    Transport transport("device");

    // first packet: header, timestamp, SysEx start and data
    std::vector<uint8_t> first = {0x80, 0x81, 0xf0, 0x01, 0x02};
    // continuation packet: header followed by data bytes only (no timestamp)
    std::vector<uint8_t> second = {0x80, 0x03, 0x04};
    // last packet: header, data, timestamp and SysEx end
    std::vector<uint8_t> third = {0x80, 0x05, 0x81, 0xf7};

    transport.receive(first.data(), first.size());
    transport.receive(second.data(), second.size());
    transport.receive(third.data(), third.size());

    EXPECT_EQ(std::vector<uint8_t>({0xf0, 0x01, 0x02, 0x03, 0x04, 0x05, 0xf7}), bleState().decoded);
}

TEST_F(BLEMIDI_Reception, channelVoiceMessageFollowingASysEx)
{
    EXPECT_EQ(std::vector<uint8_t>({0xf0, 0x01, 0xf7, 0x90, 0x40, 0x7f}),
              receive({0x80, 0x81, 0xf0, 0x01, 0x81, 0xf7, 0x81, 0x90, 0x40, 0x7f}));
}

} // namespace

END_BLEMIDI_NAMESPACE
