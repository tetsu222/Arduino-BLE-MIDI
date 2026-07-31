#pragma once

/*! \brief Create a transport and a MIDI interface for the given hardware backend.

    Every hardware header defines BLEMIDI_CREATE_CUSTOM_INSTANCE,
    BLEMIDI_CREATE_INSTANCE and BLEMIDI_CREATE_DEFAULT_INSTANCE in terms of
    these macros, so only the backend type and the default device name differ.
 */
#define BLEMIDI_CREATE_CUSTOM_INSTANCE_FOR(Hardware, DeviceName, Name, _Settings)                                              \
    BLEMIDI_NAMESPACE::BLEMIDI_Transport<BLEMIDI_NAMESPACE::Hardware<_Settings>, _Settings> BLE##Name(DeviceName);             \
    MIDI_NAMESPACE::MidiInterface<BLEMIDI_NAMESPACE::BLEMIDI_Transport<BLEMIDI_NAMESPACE::Hardware<_Settings>, _Settings>,     \
                                  BLEMIDI_NAMESPACE::MySettings>                                                               \
        Name((BLEMIDI_NAMESPACE::BLEMIDI_Transport<BLEMIDI_NAMESPACE::Hardware<_Settings>, _Settings> &)BLE##Name);
