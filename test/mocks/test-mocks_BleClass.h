#pragma once

#include <deque>
#include <string>
#include <vector>

#include "test-mocks_Arduino.h"

#include <BLEMIDI_Transport.h>

namespace test_mocks {

// The transport owns its BLE class by value and keeps it private, so the mock
// records everything in a shared state that the tests can inspect.
struct BleState
{
    std::string deviceName;
    bool begun = false;
    bool ended = false;

    // Packets sent over BLE (one entry per write() call from the transport)
    std::vector<std::vector<uint8_t>> packets;
    // Bytes decoded by the transport out of incoming BLE packets, in order
    std::vector<uint8_t> decoded;
    // Bytes handed to the transport through available()
    std::deque<uint8_t> incoming;
};

inline BleState &bleState()
{
    static BleState state;
    return state;
}

inline void resetBleState()
{
    bleState() = BleState();
}

// Stands in for the hardware specific BLE classes (BLEMIDI_ESP32, BLEMIDI_nRF52, ...).
template <class _Settings = BLEMIDI_NAMESPACE::DefaultSettings>
class BleClassMock
{
public:
    bool begin(const char *name, BLEMIDI_NAMESPACE::BLEMIDI_Transport<BleClassMock<_Settings>, _Settings> *)
    {
        bleState().deviceName = name;
        bleState().begun = true;
        return true;
    }

    void end()
    {
        bleState().ended = true;
    }

    void write(uint8_t *buffer, size_t length)
    {
        bleState().packets.push_back(std::vector<uint8_t>(buffer, buffer + length));
    }

    bool available(uint8_t *pvBuffer)
    {
        auto &incoming = bleState().incoming;
        if (incoming.empty())
            return false;

        *pvBuffer = incoming.front();
        incoming.pop_front();
        return true;
    }

    void add(uint8_t value)
    {
        bleState().decoded.push_back(value);
    }
};

} // namespace test_mocks
