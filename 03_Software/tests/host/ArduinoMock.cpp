#include "Arduino.h"
namespace { uint32_t mockMillisValue = 0; }
SerialMock Serial;
uint32_t millis() { return mockMillisValue; }
void setMockMillis(uint32_t value) { mockMillisValue = value; }
