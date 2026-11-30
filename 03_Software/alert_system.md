# Alert behavior

The repository contains alert logic in both the active PlatformIO firmware and the legacy Arduino sketch. Their rules are different and should not be treated as interchangeable.

## Legacy sketch

`AlertManager` uses the configurable thresholds in `AulaViva/Config.h`:

| Measurement | Warning | High |
|---|---:|---:|
| CO₂ | 1000 ppm | 2000 ppm |
| PM2.5 | 25 µg/m³ | 100 µg/m³ |
| Relative humidity | 70% | 85% |

These are project settings for the software interface, not medical, legal, building-code, or safety limits. Temperature has no threshold. The legacy manager requires valid, finite readings with a recognized source, marks expired values stale, and prioritizes a valid warning or high reading over an unrelated stale sensor. Invalid or unavailable values do not trigger concentration alerts.

## Active PlatformIO firmware

`EnvironmentalAnalysis` currently flags temperature below 10 °C or above 35 °C. `EnvironmentalAlerts` reports whether data are unavailable, partial, normal, or require attention. It expects nine fields, including gas and distance; those two fields are not populated by the current sensor manager, so a partial-data result is expected. This status is separate from the legacy threshold alerts. The firmware has not been compiled successfully or tested on hardware.
