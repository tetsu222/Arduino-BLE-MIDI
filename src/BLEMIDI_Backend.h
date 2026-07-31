#pragma once

#include "BLEMIDI_Namespace.h"
#include "BLEMIDI_Transport.h"

BEGIN_BLEMIDI_NAMESPACE

/*! \brief Common base for all hardware backends.

    Holds the transport it is bound to and forwards incoming data and
    connection events to it. _Backend is the derived class (CRTP), so
    the base can call into hardware specific code (like end()).
 */
template <class _Backend, class _Settings>
class BLEMIDI_Backend
{
public:
    using Transport = BLEMIDI_Transport<_Backend, _Settings>;

    void receive(uint8_t *buffer, size_t length)
    {
        // forward the buffer so it can be parsed
        _bleMidiTransport->receive(buffer, length);
    }

    void connected()
    {
        if (_bleMidiTransport->_connectedCallback)
            _bleMidiTransport->_connectedCallback();
    }

    void disconnected()
    {
        if (_bleMidiTransport->_disconnectedCallback)
            _bleMidiTransport->_disconnectedCallback();
    }

protected:
    Transport *_bleMidiTransport = nullptr;
};

END_BLEMIDI_NAMESPACE
