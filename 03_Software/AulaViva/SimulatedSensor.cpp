#include "SimulatedSensor.h"
#include <math.h>

void SimulatedSensor::fill(MeasurementSnapshot& snapshot, uint32_t nowMs) {
  const float phase = (nowMs % 60000UL) / 60000.0f * 6.2831853f;
  snapshot.co2Ppm = makeReading(760.0f + 260.0f * sinf(phase), DataSource::SIMULATED, nowMs, 400.0f, 5000.0f);
  snapshot.pm25UgM3 = makeReading(9.0f + 5.0f * sinf(phase * 0.7f), DataSource::SIMULATED, nowMs, 0.0f, 1000.0f);
  snapshot.temperatureC = makeReading(22.0f + 1.2f * sinf(phase * 0.3f), DataSource::SIMULATED, nowMs, -40.0f, 85.0f);
  snapshot.humidityPct = makeReading(48.0f + 8.0f * sinf(phase * 0.4f), DataSource::SIMULATED, nowMs, 0.0f, 100.0f);
  ++snapshot.sequence;
}
