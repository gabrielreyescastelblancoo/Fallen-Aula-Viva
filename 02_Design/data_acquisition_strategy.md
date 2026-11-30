# AulaViva preliminary data acquisition strategy

## Purpose and current status

This plan describes how AulaViva should acquire, validate and present data from the SCD41, BME280 and PMS5003. The ESP32 should keep their readings independent because the sensors have different update rates and report different properties.

This strategy describes the intended measurement behavior and the legacy Arduino sketch. That sketch defaults to `SIMULATED_DATA` and updates simulation once per second; its sensor adapters remain placeholders. The separate PlatformIO firmware contains SCD41/BME280 acquisition and PMS5003 UART parsing, but it has not been compiled successfully or tested on hardware. Software timing settings do not establish physical sensor timing.

## What each sensor contributes

| Sensor | Main AulaViva measurement | Acquisition notes |
|---|---|---|
| **Sensirion SCD41** | CO2 concentration in ppm. | The SCD41 also returns temperature and relative humidity, but the existing design uses the BME280 as the displayed source for those values. SCD41 temperature and humidity can remain diagnostics if the data model is later extended deliberately. |
| **Bosch BME280** | Temperature in °C and relative humidity in %. | Pressure is available from the sensor but is optional for the current classroom display. The chip supports I2C or SPI; actual module interface and configuration must be confirmed. |
| **Plantower PMS5003** | Particulate matter, with PM2.5 in µg/m³ planned for the display. | It sends UART frames rather than returning a value on request at an arbitrary interval. The parser selects Data2, the manual's CF=1 standard PM2.5 field. Data5 is the atmospheric-environment field and is not used. The exact module revision and live frame behavior remain unverified. |

CO2 and PM2.5 are different measurements and must remain separate in the interface, alerts and stored records. CO2 is not a direct measurement of viruses or infection risk.

## Preliminary acquisition intervals

These are proposed starting points for a future integration, not tested settings or claims about required sensor timing.

| Data path | Preliminary design decision | Manufacturer behavior and reason |
|---|---|---|
| SCD41 CO2 | Start with normal periodic mode and read only when the sensor reports data ready, nominally once every 5 seconds. | Sensirion documents a 5-second periodic update interval. The SCD41's typical CO2 response time is about 60 seconds under the datasheet's evaluation conditions, so reading more often would not create equally fast physical response. |
| BME280 temperature/RH | Begin with one acquisition every 5 seconds as a project setting. Confirm mode and oversampling on the selected module. | This is a proposed classroom trend interval, not a Bosch-required rate. Bosch's chip current figure depends on enabled measurements and configuration; the module and needed response must be checked. |
| PMS5003 PM2.5 | Keep the sensor active during each monitoring session and parse every complete valid UART frame. Update the current value on a new valid frame. | The manual describes active stable-mode output around every 2.3 seconds and fast-mode output around every 200–800 ms depending on changes. These are sensor-generated frame timings, not a host polling interval. |
| Combined history record | Initially, create a combined record on a 5-second schedule, but preserve the individual acquisition time and validity of each field. Alternatively, store records when each sensor produces a new reading if the eventual logger supports per-sensor records. | A snapshot may contain values acquired at different times. Its record time must not make older fields look like new measurements. If the existing capacity of 60 entries is retained at one entry every 5 seconds, it represents about five minutes of snapshots, not a full-day history. |
| Dashboard redraw | Redraw at most once per second when there is new data or a status change; update an alert message as soon as its input reading changes. | This is a proposed display policy, separate from sensor sampling. The current simulated display interval of 500 ms is not a hardware sampling requirement. |

The current READING_STALE_AFTER_MS setting is 10 seconds. This is a project timeout, not a manufacturer specification. It may be workable for the proposed 5-second SCD41 and BME280 intervals, subject to observed delivery timing, but it would label a 30-second SCD41 low-power periodic reading stale before the next expected update. If a slower mode is chosen, revise the stale timeout with an explicit margin based on measured timing. Do not change the timeout silently or mark a delayed reading fresh.

Sensirion also documents a low-power periodic mode with an update interval of approximately 30 seconds and lower typical sensor current, plus SCD41 single-shot operation at a much slower cadence. These are possible future options only if that cadence still answers the classroom monitoring question. A slower update provides fewer observations of changing conditions. With current software settings, ten distinct baseline samples inside 55 seconds, a 10-second stale timeout and 10-second anomaly confirmation/recovery periods are compatible with the proposed 5-second SCD41 mode in timestamp simulations. They are not compatible with 30-second low-power updates: a value is stale before the next update and ten samples cannot fit in the baseline window. A slower mode would require reviewing freshness and detector settings together; no such timing changes are made here.

The PMS5003 manual distinguishes active frame timing from wake settling. It describes stable-mode frames about every 2.3 seconds and faster frames around 200–800 ms; these are transmissions while active, not a universal 30-second sampling interval. The manual recommends allowing at least 30 seconds after wake before relying on stable readings. Host cadence fixtures use generated timestamps only; they are not sensor measurements.

## Timestamps and validation

The legacy `Reading` structure has a monotonic `updatedAtMs` field, optional `epochSeconds` with a `hasEpochTime` flag, a validity flag, and a `DataSource`. The separate PlatformIO `EnvironmentalData` stores per-measurement elapsed-time timestamps. In either implementation, stamp a field when that sensor provides a new sample; do not make cached data look new because a later loop or display update occurred. Use the fields as follows:

- Record updatedAtMs when that sensor's valid sample is received, not when the display is redrawn or when another sensor updates.
- Use wrap-safe elapsed-time comparisons on the monotonic millisecond counter for freshness. It is appropriate for durations but is not a calendar clock.
- Set wall-clock time only when an RTC or other trusted time source has been configured and checked. If no trusted time exists, keep hasEpochTime false and show that time is unavailable.
- Give each sensor value its own timestamp. A combined snapshot can assemble the latest values, but it must not imply they were all sampled simultaneously.
- Validate each value before setting valid: check the sensor/library status, finite numeric values, documented output bounds for the confirmed model, correct units, and freshness. For PMS5003, also check frame header, frame length and checksum before accepting fields.
- Keep sensor state (NOT_CONFIGURED, READY or ERROR) separate from whether its latest reading is fresh. A module can be initialized while a reading is delayed.
- Use makeReading() or an equivalent single validation path when hardware adapters are implemented. The supplied source tag is retained even when validation rejects the value; its valid flag remains false and consumers must still reject it. NONE represents an unavailable source, while an unrecognized enum value remains invalid rather than being converted into a missing reading.

Do not invent tighter plausibility limits than the selected sensor documentation supports. Any additional project-level sanity checks should be named and documented separately from the device's specified measurement range.

## Missing, invalid, stale and delayed data

Handle these conditions separately:

| Condition | Meaning | Proposed handling |
|---|---|---|
| Missing / not configured | The sensor is absent, its adapter is not implemented, or initialization did not succeed. | Keep that field unavailable. Show -- or a clear unavailable status. Continue displaying other independently valid sensors. |
| Invalid sample | Communication succeeded or data arrived, but the value is non-finite, outside the confirmed supported range, or the PMS5003 frame failed validation. | Do not pass it to alerts or use it as a valid measurement. Record the sensor error/state. Do not replace it with simulated data in hardware mode. |
| Delayed sample | The sensor has not yet produced its next sample, but its age remains within the selected freshness window. | Keep the last valid value with its original timestamp and show its age or status where useful. Do not update its timestamp just because the main loop checked again. |
| Stale sample | The last valid sample has exceeded the configured freshness limit. | Mark it stale and exclude it from current alerts and combined “current” summaries. The display may show a clearly labeled last value, or use --; never present it as current without a stale label. |
| Sensor error | Initialization or repeated communication fails. | Set that sensor's state to ERROR, provide a concise message, and allow other sensor channels to continue. Restore READY only after a successful recovery. |
| Warming / settling | A sensor is intentionally starting or returning from sleep. | Report a warming/unavailable state until data are valid. For the PMS5003, its manual says stable data should be allowed at least 30 seconds after waking. Do not fill that interval with an old or simulated PM value. |

The current Reading structure does not include a detailed quality reason or a separate last-attempt timestamp. SensorState provides coarse device status. If the interface later needs to distinguish unplugged, checksum-error, warming and stale states in detail, plan those fields explicitly instead of overloading valid. Serial output labels a rejected reading with a recognized source INVALID, a default missing reading UNAVAILABLE, and a valid but old reading STALE.

## Hardware and simulation sources

The project uses DataSource values SIMULATED, HARDWARE and NONE. Preserve that distinction from acquisition through display, alerts, history and serial output.

- When simulation mode is enabled, label the display and logs clearly as “SIMULATION - NOT REAL”. The existing simulation generator tags values as SIMULATED.
- In hardware mode, accept only values returned by initialized hardware adapters and tagged HARDWARE.
- If a hardware sensor fails or is unavailable, leave its measurement missing/invalid and report its status. Never silently substitute an example value.
- Do not combine simulated and hardware readings into one unlabeled snapshot. If mixed-source operation is ever introduced for a specific development purpose, identify the source beside each field and make the mode obvious.
- Until physical modules are confirmed and the adapters are implemented, the current firmware remains in simulated-data mode. Its generated values are software examples, not environmental measurements.

## Presenting the readings together

The dashboard should group the latest CO2, PM2.5, temperature and humidity values, with units and a shared device status. Internally, retain an independent timestamp, validity and source for each field. In the first hardware data policy, use BME280 for displayed temperature/RH and reserve SCD41 T/RH for diagnostics; do not average or silently substitute between those two sensors.

A compact screen can show a value only when it is valid and fresh, and show --, STALE or SENSOR ERROR otherwise. Include a persistent simulation label in simulated mode. Where space permits, show a small age indicator or a last-update time. If the readings are acquired at different times, state that they are the latest available values rather than a synchronized sample.

Alerts should use only the corresponding valid, fresh, hardware-sourced values in hardware mode. A stale or invalid channel should produce a sensor-status message, not a high air-quality alert. Project warning thresholds remain configurable settings and should not be described as universal health or safety limits.

## Sampling and power management

Sampling choices affect both the detail of the classroom record and energy use:

- A five-second SCD41 periodic schedule gives more frequent updates than its 30-second low-power mode, but Sensirion reports higher average sensor current for normal periodic operation.
- The BME280 is low power at chip level, but breakout current and the chosen measurement settings still matter. Avoid unnecessary conversions while maintaining enough updates to see relevant classroom changes.
- The PMS5003 should stay active during a continuous monitoring session if particle changes during that session matter. Its standby figure is much lower in the manual, but sleep creates a data gap and requires at least 30 seconds after wake before stable data should be relied on.
- Wi-Fi transmission can add ESP32 radio activity. A future wireless feature can queue non-urgent records and send them in batches, while keeping local measurement and alerts independent.
- Redrawing the OLED less often reduces processor and bus work; blanking or dimming the exact module may reduce display load, but should not hide an alert or interfere with sensor acquisition.

The sampling and stale-reading settings must be revised together. A slower interval is acceptable only if it retains the changes the project intends to demonstrate, and the interface must mark expected gaps rather than displaying old values as new.

## Future test plan

No acquisition tests have been run because the physical sensors and board are not available. After the exact modules are obtained and identified:

1. Record module models/revisions, matching manuals, interfaces and selected acquisition settings.
2. Check timestamps over a controlled interval. Compare measured update intervals and jitter with each sensor's documented or selected cadence; verify that each field keeps its own acquisition time.
3. Run each sensor independently. For the SCD41, check data-ready behavior and response over time. For the BME280, record chosen measurement settings. For the PMS5003, verify frame synchronization, length, checksum, field selection and frame arrival timing.
4. Observe stability in a stable environment over a documented period. Save raw, timestamped records and conditions; do not infer accuracy from a steady display alone.
5. Compare against suitable independent reference instruments if accuracy is being assessed. Record the reference model and conditions. Do not expect SCD41 and BME280 temperature/humidity readings to match exactly because they are separate sensors with different placement and thermal behavior.
6. Apply a real environmental change under safe, documented conditions and check whether the selected intervals show its timing without misleading delays. The SCD41 datasheet gives a typical CO2 response time of about 60 seconds under evaluation conditions; do not treat a five-second output interval as a five-second physical response.
7. Test disconnected sensors, invalid numerical values, bad PMS5003 checksums, delayed samples and recovery. Confirm stale channels are excluded from alerts while other sensors continue.
8. Verify mode labeling end to end: simulated values remain marked simulated, hardware values are marked hardware only after real acquisition, and hardware errors never fall back to simulation.
9. Compare normal and lower-power acquisition settings over the same conditions. Record data gaps, current measurements and whether the slower cadence still supports the intended classroom observations.

All results must be recorded only after the tests are actually performed. No measurement, stability result or hardware behavior is claimed in this plan.

## References

- [Sensirion SCD4x datasheet](https://sensirion.com/media/documents/48C4B7FB/67FE0194/CD_DS_SCD4x_Datasheet_D1.pdf) — periodic and low-power update intervals, response time, data-ready behavior and SCD41 specifications.
- [Bosch BME280 datasheet](https://www.bosch-sensortec.com/media/boschsensortec/downloads/datasheets/bst-bme280-ds002.pdf) — measurement interfaces, measurement configuration and chip specifications.
- [Plantower PMS5003 V2.3 manual hosted by Adafruit](https://cdn-shop.adafruit.com/product-files/3686/plantower-pms5003-manual_v2-3.pdf) — UART frames, particle fields, active output cadence and wake settling.
- [Espressif ESP32 Series datasheet](https://documentation.espressif.com/esp32_datasheet_en.html) — SoC interfaces and power modes; exact board details remain necessary.
