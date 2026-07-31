#include <gtest/gtest.h>

#include "mocks/test-mocks_BleClass.h"

BEGIN_BLEMIDI_NAMESPACE

namespace {

using test_mocks::bleState;
using test_mocks::BleClassMock;
using test_mocks::resetBleState;
using test_mocks::setMillis;

struct SmallSettings : public DefaultSettings
{
    static const short MaxBufferSize = 8;
};

typedef BLEMIDI_Transport<BleClassMock<DefaultSettings>> Transport;
typedef BLEMIDI_Transport<BleClassMock<SmallSettings>, SmallSettings> SmallTransport;

class BLEMIDI_Transmission : public ::testing::Test
{
protected:
    void SetUp() override
    {
        resetBleState();
        setMillis(0x1234);
    }
};

TEST_F(BLEMIDI_Transmission, beginTransmissionWritesHeaderAndTimestamp)
{
    Transport transport("device");

    ASSERT_TRUE(transport.beginTransmission(MIDI_NAMESPACE::NoteOn));
    transport.write(0x9b);
    transport.write(0x0c);
    transport.write(0x64);
    transport.endTransmission();

    // header = 6 upper bits of the timestamp | 0x80, timestamp = 7 lower bits | 0x80
    const uint8_t header = ((0x1234 >> 7) & 0x3f) | 0x80;
    const uint8_t timestamp = (0x1234 & 0x7f) | 0x80;

    ASSERT_EQ(1u, bleState().packets.size());
    EXPECT_EQ(std::vector<uint8_t>({header, timestamp, 0x9b, 0x0c, 0x64}), bleState().packets[0]);
}

TEST_F(BLEMIDI_Transmission, timestampWrapsAfter13Bits)
{
    setMillis(0x2001); // 13 bits only: wraps to 0x0001
    Transport transport("device");

    transport.beginTransmission(MIDI_NAMESPACE::NoteOn);
    transport.write(0x90);
    transport.endTransmission();

    ASSERT_EQ(1u, bleState().packets.size());
    EXPECT_EQ(0x80, bleState().packets[0][0]);
    EXPECT_EQ(0x81, bleState().packets[0][1]);
}

TEST_F(BLEMIDI_Transmission, eachTransmissionIsSentAsASinglePacket)
{
    Transport transport("device");

    for (int i = 0; i < 3; i++)
    {
        transport.beginTransmission(MIDI_NAMESPACE::NoteOn);
        transport.write(0x90);
        transport.write(byte(0x40 + i));
        transport.write(0x7f);
        transport.endTransmission();
    }

    ASSERT_EQ(3u, bleState().packets.size());
    for (size_t i = 0; i < bleState().packets.size(); i++)
    {
        const auto &packet = bleState().packets[i];
        ASSERT_EQ(5u, packet.size());
        EXPECT_EQ(0x90, packet[2]);
        EXPECT_EQ(0x40 + int(i), packet[3]);
    }
}

TEST_F(BLEMIDI_Transmission, bufferOverflowFlushesAndKeepsTheHeaderByte)
{
    SmallTransport transport("device"); // 8 byte buffer

    transport.beginTransmission(MIDI_NAMESPACE::SystemExclusive);
    for (int i = 0; i < 10; i++)
        transport.write(byte(i));
    transport.endTransmission();

    const uint8_t header = ((0x1234 >> 7) & 0x3f) | 0x80;
    const uint8_t timestamp = (0x1234 & 0x7f) | 0x80;

    ASSERT_EQ(2u, bleState().packets.size());
    // first (full) packet: header, timestamp and the first 6 data bytes
    EXPECT_EQ(std::vector<uint8_t>({header, timestamp, 0, 1, 2, 3, 4, 5}), bleState().packets[0]);
    // the header byte is kept at the start of the following packet
    EXPECT_EQ(std::vector<uint8_t>({header, 6, 7, 8, 9}), bleState().packets[1]);
}

TEST_F(BLEMIDI_Transmission, sysExEndIsPrecededByATimestampByte)
{
    Transport transport("device");

    transport.beginTransmission(MIDI_NAMESPACE::SystemExclusive);
    transport.write(MIDI_NAMESPACE::SystemExclusiveStart);
    transport.write(0x01);
    transport.write(0x02);
    transport.write(MIDI_NAMESPACE::SystemExclusiveEnd);
    transport.endTransmission();

    const uint8_t header = ((0x1234 >> 7) & 0x3f) | 0x80;
    const uint8_t timestamp = (0x1234 & 0x7f) | 0x80;

    ASSERT_EQ(1u, bleState().packets.size());
    EXPECT_EQ(std::vector<uint8_t>({header, timestamp, 0xf0, 0x01, 0x02, timestamp, 0xf7}),
              bleState().packets[0]);
}

TEST_F(BLEMIDI_Transmission, beginAndEndAreForwardedToTheBleClass)
{
    Transport transport("my device");

    EXPECT_FALSE(bleState().begun);
    transport.begin();
    EXPECT_TRUE(bleState().begun);
    EXPECT_EQ("my device", bleState().deviceName);

    EXPECT_FALSE(bleState().ended);
    transport.end();
    EXPECT_TRUE(bleState().ended);
}

TEST_F(BLEMIDI_Transmission, setNameChangesTheAdvertisedName)
{
    Transport transport("original");

    transport.setName("renamed").begin();

    EXPECT_EQ("renamed", bleState().deviceName);
}

TEST_F(BLEMIDI_Transmission, availableReadsOneByteAtATimeFromTheBleClass)
{
    Transport transport("device");

    EXPECT_EQ(0u, transport.available());

    bleState().incoming.push_back(0x90);
    bleState().incoming.push_back(0x40);

    EXPECT_EQ(1u, transport.available());
    EXPECT_EQ(0x90, transport.read());
    EXPECT_EQ(1u, transport.available());
    EXPECT_EQ(0x40, transport.read());
    EXPECT_EQ(0u, transport.available());
}

TEST_F(BLEMIDI_Transmission, connectionHandlersAreStored)
{
    Transport transport("device");

    static bool connected;
    static bool disconnected;
    static std::string connectedName;
    connected = disconnected = false;
    connectedName.clear();

    transport.setHandleConnected([]() { connected = true; });
    transport.setHandleConnected([](char *name) { connectedName = name; });
    transport.setHandleDisconnected([]() { disconnected = true; });

    ASSERT_NE(nullptr, transport._connectedCallback);
    ASSERT_NE(nullptr, transport._connectedCallbackDeviceName);
    ASSERT_NE(nullptr, transport._disconnectedCallback);

    char name[] = "device";
    transport._connectedCallback();
    transport._connectedCallbackDeviceName(name);
    transport._disconnectedCallback();

    EXPECT_TRUE(connected);
    EXPECT_TRUE(disconnected);
    EXPECT_EQ("device", connectedName);
}

} // namespace

END_BLEMIDI_NAMESPACE
