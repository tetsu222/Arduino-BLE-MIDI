#pragma once

#include <inttypes.h>

// Minimal replacement of the Arduino runtime functions used by the library,
// so the transport can be compiled and tested on the host.
unsigned long millis();

namespace test_mocks {

void setMillis(unsigned long value);

} // namespace test_mocks
