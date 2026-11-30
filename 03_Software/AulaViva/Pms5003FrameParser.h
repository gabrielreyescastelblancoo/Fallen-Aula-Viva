#pragma once

#include <stddef.h>
#include <stdint.h>

constexpr size_t PMS5003_FRAME_SIZE_BYTES = 32;
constexpr uint16_t PMS5003_PROTOCOL_DATA_LENGTH_BYTES = 28;

// Parses one complete PMS5003 active-mode frame. The returned PM2.5 value is
// Data2 (CF=1 standard-particle concentration), not Data5 (atmospheric data).
bool parsePms5003Frame(const uint8_t* frame, size_t length,
                       uint16_t& pm25StandardUgM3);
