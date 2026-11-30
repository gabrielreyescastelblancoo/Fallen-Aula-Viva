#include "Pms5003FrameParser.h"

namespace {
constexpr size_t START_1_OFFSET = 0;
constexpr size_t START_2_OFFSET = 1;
constexpr size_t LENGTH_HIGH_OFFSET = 2;
constexpr size_t LENGTH_LOW_OFFSET = 3;
constexpr size_t PM25_STANDARD_HIGH_OFFSET = 6;
constexpr size_t PM25_STANDARD_LOW_OFFSET = 7;
constexpr size_t CHECKSUM_HIGH_OFFSET = 30;
constexpr size_t CHECKSUM_LOW_OFFSET = 31;
constexpr size_t CHECKSUM_BYTES = 30;
}

bool parsePms5003Frame(const uint8_t* frame, size_t length,
                       uint16_t& pm25StandardUgM3) {
  if (frame == 0 || length != PMS5003_FRAME_SIZE_BYTES) return false;
  if (frame[START_1_OFFSET] != 0x42 || frame[START_2_OFFSET] != 0x4d) return false;

  const uint16_t declaredLength = static_cast<uint16_t>(frame[LENGTH_HIGH_OFFSET]) << 8 |
                                  frame[LENGTH_LOW_OFFSET];
  if (declaredLength != PMS5003_PROTOCOL_DATA_LENGTH_BYTES) return false;

  uint16_t checksum = 0;
  for (size_t i = 0; i < CHECKSUM_BYTES; ++i) checksum += frame[i];
  const uint16_t receivedChecksum =
      static_cast<uint16_t>(frame[CHECKSUM_HIGH_OFFSET]) << 8 |
      frame[CHECKSUM_LOW_OFFSET];
  if (checksum != receivedChecksum) return false;

  const uint16_t parsedPm25 =
      static_cast<uint16_t>(frame[PM25_STANDARD_HIGH_OFFSET]) << 8 |
      frame[PM25_STANDARD_LOW_OFFSET];
  pm25StandardUgM3 = parsedPm25;
  return true;
}
