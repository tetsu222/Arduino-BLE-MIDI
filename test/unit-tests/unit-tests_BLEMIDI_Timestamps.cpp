#include <gtest/gtest.h>

#include "mocks/test-mocks_BleClass.h"

BEGIN_BLEMIDI_NAMESPACE

namespace {

using test_mocks::BleClassMock;
using test_mocks::setMillis;

// getMidiTimestamp/setMidiTimestamp are protected, reach them through a subclass.
class TimestampAccessor : public BLEMIDI_Transport<BleClassMock<DefaultSettings>>
{
public:
    TimestampAccessor()
        : BLEMIDI_Transport<BleClassMock<DefaultSettings>>("device")
    {
    }

    using BLEMIDI_Transport<BleClassMock<DefaultSettings>>::getMidiTimestamp;
    using BLEMIDI_Transport<BleClassMock<DefaultSettings>>::setMidiTimestamp;
};

TEST(BLEMIDI_Timestamps, headerAndTimestampBytesAlwaysHaveTheirMsbSet)
{
    const unsigned long times[] = {0, 1, 0x7f, 0x80, 0x1fff, 0x2000, 0xffffffff};

    for (auto time : times)
    {
        setMillis(time);

        uint8_t header = 0;
        uint8_t timestamp = 0;
        TimestampAccessor::getMidiTimestamp(&header, &timestamp);

        EXPECT_EQ(0x80, header & 0x80) << "for millis " << time;
        EXPECT_EQ(0x80, timestamp & 0x80) << "for millis " << time;
        EXPECT_EQ(time & 0x1fff, TimestampAccessor::setMidiTimestamp(header, timestamp))
            << "for millis " << time;
    }
}

TEST(BLEMIDI_Timestamps, timestampIsSplitInSixAndSevenBits)
{
    setMillis(0x1fff);

    uint8_t header = 0;
    uint8_t timestamp = 0;
    TimestampAccessor::getMidiTimestamp(&header, &timestamp);

    EXPECT_EQ(0xbf, header);    // 6 bits, all set
    EXPECT_EQ(0xff, timestamp); // 7 bits, all set
}

TEST(BLEMIDI_Timestamps, setMidiTimestampIgnoresTheMsbOfBothBytes)
{
    EXPECT_EQ(0u, TimestampAccessor::setMidiTimestamp(0x80, 0x80));
    EXPECT_EQ(1u, TimestampAccessor::setMidiTimestamp(0x80, 0x81));
    EXPECT_EQ(128u, TimestampAccessor::setMidiTimestamp(0x81, 0x80));
    EXPECT_EQ(0x1fffu, TimestampAccessor::setMidiTimestamp(0xff, 0xff));
}

} // namespace

END_BLEMIDI_NAMESPACE
