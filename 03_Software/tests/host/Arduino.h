#pragma once
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <string>
#include <type_traits>

#ifndef NAN
#define NAN std::numeric_limits<float>::quiet_NaN()
#endif

uint32_t millis();
void setMockMillis(uint32_t value);

class SerialMock {
 public:
  void begin(unsigned long) {}
  void println(const char* text) { output += text; output += '\n'; }
  void print(const char* text) { output += text; }
  size_t print(double value, int digits = 2) {
    char buffer[64];
    const int length = std::snprintf(buffer, sizeof(buffer), "%.*f", digits, value);
    if (length <= 0) return 0;
    output.append(buffer, static_cast<size_t>(length < (int)sizeof(buffer) ? length : (int)sizeof(buffer) - 1));
    return static_cast<size_t>(length);
  }
  template <typename... Args>
  int printf(const char* format, Args... args) {
    char buffer[512];
    const int length = std::snprintf(buffer, sizeof(buffer), format, args...);
    if (length > 0) output.append(buffer, static_cast<size_t>(length < (int)sizeof(buffer) ? length : (int)sizeof(buffer)-1));
    return length;
  }
  void clear() { output.clear(); }
  std::string output;
};
extern SerialMock Serial;
