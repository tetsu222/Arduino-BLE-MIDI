cmake_minimum_required(VERSION 3.14)
project(arduino_ble_midi_tests CXX)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG release-1.12.1
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

# The BLE-MIDI transport is built on top of the Arduino MIDI Library (it only
# uses its header-only definitions here, no Arduino hardware is involved).
FetchContent_Declare(
    arduino_midi_library
    GIT_REPOSITORY https://github.com/FortySevenEffects/arduino_midi_library.git
    GIT_TAG 5.0.2
)
FetchContent_Populate(arduino_midi_library)

enable_testing()

add_executable(unit-tests
    unit-tests/unit-tests_BLEMIDI_Transmission.cpp
    unit-tests/unit-tests_BLEMIDI_Reception.cpp
    unit-tests/unit-tests_BLEMIDI_Timestamps.cpp
    mocks/test-mocks_Arduino.cpp
)

target_include_directories(unit-tests PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${CMAKE_CURRENT_SOURCE_DIR}/../src"
    "${arduino_midi_library_SOURCE_DIR}/src"
)

target_link_libraries(unit-tests gtest gtest_main)

add_test(NAME unit-tests COMMAND unit-tests --gtest_color=yes)
