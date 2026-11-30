#pragma once
#include "AppTypes.h"
#include "AlertManager.h"
class DisplayManager {
 public:
  bool begin();
  void render(const MeasurementSnapshot& snapshot, const AlertResult& alert, uint32_t nowMs);
  static void formatDashboard(const MeasurementSnapshot& snapshot, const AlertResult& alert,
                              char* output, size_t capacity, uint32_t nowMs);
};
