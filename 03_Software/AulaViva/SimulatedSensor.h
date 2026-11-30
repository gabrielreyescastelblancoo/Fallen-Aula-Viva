#pragma once
#include "AppTypes.h"
class SimulatedSensor {
 public:
  static void fill(MeasurementSnapshot& snapshot, uint32_t nowMs);
};
