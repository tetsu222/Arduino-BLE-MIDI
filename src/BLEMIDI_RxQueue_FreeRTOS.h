#pragma once

#include "BLEMIDI_Namespace.h"
#include "BLEMIDI_Defs.h"

BEGIN_BLEMIDI_NAMESPACE

/*! \brief FreeRTOS queue holding the bytes received from the BLE stack.

    Used to communicate between the 2 cores of the ESP32:
    core_0 runs the sketch, core_1 runs the BLE stack.
 */
template <class _Settings>
class BLEMIDI_RxQueue_FreeRTOS
{
public:
    void begin()
    {
        mRxQueue = xQueueCreate(_Settings::MaxBufferSize, sizeof(uint8_t));
    }

    void reset()
    {
        xQueueReset(mRxQueue);
    }

    // return 1 byte from the queue, immediately when the queue is empty
    bool available(byte *pvBuffer)
    {
        return xQueueReceive(mRxQueue, (void *)pvBuffer, 0);
    }

    void add(byte value, TickType_t ticksToWait = portMAX_DELAY)
    {
        // called from BLE-MIDI, to add it to a buffer here
        xQueueSend(mRxQueue, &value, ticksToWait);
    }

protected:
    QueueHandle_t mRxQueue = nullptr;
};

END_BLEMIDI_NAMESPACE
