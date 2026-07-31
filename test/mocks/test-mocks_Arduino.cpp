#include "test-mocks_Arduino.h"

namespace {

unsigned long sMillis = 0;

} // namespace

unsigned long millis()
{
    return sMillis;
}

namespace test_mocks {

void setMillis(unsigned long value)
{
    sMillis = value;
}

} // namespace test_mocks
