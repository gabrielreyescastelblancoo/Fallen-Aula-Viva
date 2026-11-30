#pragma once
#include "AppTypes.h"
#include "Config.h"
#include "Scd41Sensor.h"
#include "Bme280Sensor.h"
#include "Pms5003Sensor.h"
#include "SimulatedSensor.h"

class SensorManager {
 public:
  explicit SensorManager(bool simulated = SIMULATED_DATA)
      : simulated_(simulated), scdState_(SensorState::NOT_CONFIGURED),
        bmeState_(SensorState::NOT_CONFIGURED), pmsState_(SensorState::NOT_CONFIGURED) {}
  void begin();
  void update(MeasurementSnapshot& snapshot, uint32_t nowMs);
  SensorState scdState() const { return scdState_; }
  SensorState bmeState() const { return bmeState_; }
  SensorState pmsState() const { return pmsState_; }
 private:
  Scd41Sensor scd_;
  Bme280Sensor bme_;
  Pms5003Sensor pms_;
  bool simulated_;
  SensorState scdState_, bmeState_, pmsState_;
};
