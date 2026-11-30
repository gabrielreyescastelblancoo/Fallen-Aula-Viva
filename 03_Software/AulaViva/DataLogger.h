#pragma once
#include "AppTypes.h"
class DataLogger {
 public:
  bool begin();
  bool append(const MeasurementSnapshot& sample);
};
