#include "DisplayManager.h"
#include "Config.h"
#include <stdio.h>
#include <string.h>
namespace {
const char* sourceLabel(const MeasurementSnapshot& s) {
  const Reading* readings[] = {&s.co2Ppm, &s.pm25UgM3, &s.temperatureC, &s.humidityPct};
  bool hasSimulated = false;
  bool hasHardware = false;
  for (const Reading* reading : readings) {
    if (!isUsableReading(*reading)) continue;
    hasSimulated = hasSimulated || reading->source == DataSource::SIMULATED;
    hasHardware = hasHardware || reading->source == DataSource::HARDWARE;
  }
  if (hasSimulated && hasHardware) return "MIXED EXAMPLE AND SENSOR DATA";
  if (hasSimulated) return "EXAMPLE DATA - NOT SENSOR READINGS";
  if (hasHardware) return "SENSOR DATA";
  return "NO SENSOR DATA";
}
bool isStale(const Reading& reading, uint32_t nowMs) {
  return isUsableReading(reading) &&
         static_cast<uint32_t>(nowMs - reading.updatedAtMs) > READING_STALE_AFTER_MS;
}
void appendValue(char* out, size_t cap, const char* label, const Reading& reading,
                 const char* unit, int decimals, uint32_t nowMs) {
  const size_t used = strlen(out);
  if (used >= cap) return;
  if (!isUsableReading(reading)) snprintf(out+used, cap-used, "%s: -- %s\n", label, unit);
  else if (isStale(reading, nowMs)) snprintf(out+used, cap-used, "%s: -- (STALE)\n", label);
  else snprintf(out+used, cap-used, "%s: %.*f %s\n", label, decimals, (double)reading.value, unit);
}
}
bool DisplayManager::begin() { return false; } // Display dimensions and bus configuration are not confirmed.
void DisplayManager::formatDashboard(const MeasurementSnapshot& s, const AlertResult& alert,
                                     char* out, size_t cap, uint32_t nowMs) {
  if (!out || cap == 0) return;
  out[0] = '\0';
  snprintf(out, cap, "AULAVIVA | %s\n", sourceLabel(s));
  appendValue(out,cap,"CO2",s.co2Ppm,"ppm",0,nowMs);
  appendValue(out,cap,"PM2.5",s.pm25UgM3,"ug/m3",1,nowMs);
  appendValue(out,cap,"Temp",s.temperatureC,"C",1,nowMs);
  appendValue(out,cap,"RH",s.humidityPct,"%",1,nowMs);
  const size_t used = strlen(out);
  if (used < cap) snprintf(out+used,cap-used,"Alert: %s\n",alert.message);
}
void DisplayManager::render(const MeasurementSnapshot& s, const AlertResult& alert, uint32_t nowMs) {
  char dashboard[256];
  formatDashboard(s, alert, dashboard, sizeof dashboard, nowMs);
  Serial.print(dashboard); // Software preview until a display module is identified.
}
