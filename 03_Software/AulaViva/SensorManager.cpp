#include "SensorManager.h"
void SensorManager::begin() {
  // Hardware initialization stays disabled until the exact board and breakouts are known.
  if (!simulated_) {
    scdState_ = bmeState_ = pmsState_ = SensorState::NOT_CONFIGURED;
  }
}
void SensorManager::update(MeasurementSnapshot& s, uint32_t nowMs) {
  if (simulated_) {
    SimulatedSensor::fill(s, nowMs);
    return;
  }
  // Invalid values remain invalid; no simulated fallback is used in hardware mode.
  const uint32_t nextSequence = s.sequence + 1;
  s = MeasurementSnapshot{};
  s.sequence = nextSequence;
}
