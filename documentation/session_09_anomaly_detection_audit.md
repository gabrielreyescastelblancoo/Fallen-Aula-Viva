# Session 09 — Anomaly detection engineering audit

**Scope:** read-only review of the implemented detector, integration, configuration, history/data structures, current test source, and the existing Session 08 host evidence. No source code, configuration, or tests were modified. The host test suite was not rerun as part of this audit. A temporary host-side `sizeof` probe was compiled to estimate object sizes; it was not an ESP32 build.

## Overall assessment

The core calculations are understandable and bounded, and the module keeps its state separate from statistics and fixed-threshold alerts. The Session 08 evidence records 91 host checks passing. That is useful evidence for the covered deterministic cases, but it does not validate sensitivity against real sensor noise or establish behavior on an ESP32.

There are three confirmed issues to address before hardware integration:

1. **Invalid readings created by the shared `makeReading()` helper can be reported as unavailable.** `AppTypes.h` sets `source` to `NONE` whenever `makeReading()` rejects a value. `AnomalyDetector::evaluate()` checks `source == NONE` before `valid`, so those rejected readings take the `UNAVAILABLE` path. This loses the requested distinction between missing and invalid data. Current tests create an invalid value while manually retaining `HARDWARE` as its source, so they do not exercise the normal helper behavior.
2. **A normal reading after a gap can retain the previous anomaly direction.** When a gap exceeds `READING_STALE_AFTER_MS`, the detector clears the candidate count and sets `active` false for a non-sustained candidate, but leaves `state.kind` unchanged. If the next fresh sample is normal, the returned status is `NORMAL` while `result.kind` can still be `HIGH_LEVEL`, `LOW_LEVEL`, `RAPID_INCREASE`, or `RAPID_DECREASE`. The Serial reporter prints any non-`NONE` kind, producing a contradictory line such as `normal direction=high level`.
3. **A sustained event can keep its old direction after the reading crosses to the opposite side of baseline.** In the sustained branch, recovery is accepted only inside the inner band. A high-level sustained event that jumps below the baseline remains `SUSTAINED` with kind `HIGH_LEVEL` until it returns to the inner band; a low-level event has the symmetrical problem. This is a plausible reversal, not recovery, but the current output misdescribes the present deviation direction and does not start the opposite candidate.

Neither issue changes the existing `AlertManager`; they affect the new detector's quality reporting and Serial description.

## Algorithm review

### Median, MAD, and level screening

The implementation gathers prior same-metric, same-source values, orders them by measurement age for PM2.5, separately sorts a copy for the level median, and computes MAD from absolute distances to that median. The even-count median averages the two middle values. The modified score factor and its corresponding raw-deviation threshold are consistent: `0.6745 × deviation / MAD` is compared to 3.5, while the equivalent raw threshold uses approximately `3.5 × 1.4826 × MAD`. Absolute floors are applied with `max(floor, scaled MAD)`. Zero MAD does not divide; it falls back to the absolute floor and leaves the score as `NAN`.

Those calculations are correct for ordinary sensor-range values. One numerical edge remains: averaging two very large finite middle values, or subtracting values near opposite floating-point limits, can overflow. The selected sensor adapters should enforce documented physical output bounds, and the implementation should either rely on those explicit bounds or guard derived statistics against non-finite results. The current temperature validation only requires finiteness, while CO2 and PM2.5 only require non-negative values.

The floors are documented starting parameters, not validated noise estimates. The BME280 figures are chip specifications, not complete breakout or installed-station performance. PMS5003 consistency error is not temporal repeatability. The detector’s scores therefore remain screening results only.

### PM2.5 first differences

The detector compares the new value's difference from the latest prior sample with the median/MAD of prior differences. The sign is mapped to rapid increase/decrease. A candidate can become sustained when later PM2.5 levels remain outside the frozen pre-event level band; recovery is checked against that frozen level baseline. This is a coherent way to distinguish a sudden step from a persistent level shift.

The difference is expressed per sample, not per unit time. PMS5003 frame cadence can vary by mode and observed changes, and dropped/delayed frames can create a larger difference simply because more time elapsed. The same 10 µg/m³/relative floor therefore has different effective sensitivity at different sampling intervals. Before hardware use, either constrain the accepted interval, normalize changes by elapsed time with appropriately specified units/floors, or test a time-window comparison. Add tests with identical concentration changes over different intervals and with missing frames.

`pm25UgM3` has no field-identity metadata. The detector assumes the adapter supplies the PMS5003 standard-data PM2.5 field; it cannot detect whether a future adapter accidentally maps the atmospheric-environment field instead. The adapter contract and its parser tests must make that selection explicit.

## Memory and computation

The host GCC probe reported:

| Object | Host GCC 16.2 size |
|---|---:|
| `Reading` | 32 bytes |
| `MeasurementSnapshot` | 136 bytes |
| `MeasurementHistory` | 8,176 bytes |
| `MetricAnomaly` | 20 bytes |
| `AnomalyReport` | 80 bytes |
| `AnomalyDetector` | 320 bytes |

These figures use the host ABI and are not ESP32 measurements. `MeasurementHistory` dominates static storage. On an ESP32 build, `sizeof` must be checked with the selected Arduino-ESP32 toolchain because alignment and ABI can change the result.

During `evaluate()`, the fixed scratch arrays total about 1,200 bytes on a 32-bit-float/32-bit-timestamp target: values, ages, sorted values, MAD scratch, and PM difference values. The local `MeasurementSnapshot` copy and return report add roughly another 180–250 bytes depending on target structure alignment, plus compiler temporaries and called-function frames. Plan for approximately 1.4–1.6 KiB of additional call-stack use until an ESP32 map/stack measurement confirms the actual peak. This is bounded and uses no heap allocation, but should be checked against the selected task/loop stack and remaining global RAM.

Each metric scans at most 60 snapshots. Timestamp deduplication is linear within that scan and insertion sorts at most 60 values, so work is bounded and modest in absolute input size. No ESP32 timing profile has been collected.

## Timing and history review

- Unsigned subtraction is used for current freshness, baseline age, inter-reading gaps, confirmation duration, and recovery duration. It handles one `millis()` rollover when the measured interval is less than the 32-bit timer range. Like the rest of the firmware, it cannot distinguish an age spanning one or more complete `millis()` wraps; this requires a longer-lived clock or a guarantee that retained samples are replaced within one wrap period.
- Baseline age is computed relative to the current measurement's timestamp, not `nowMs`, which is appropriate when sensors update independently. The current reading is excluded by timestamp, and duplicate timestamps are deduplicated using elapsed age from that reading.
- Ten unique observations in a 55-second window fit the proposed five-second SCD41/BME280 update cadence, but only narrowly. The oldest ten-sample reading is 45 seconds behind the newest at exact five-second spacing. Jitter, missed samples, or a slower mode can cause warm-up to remain incomplete.
- The project's data-acquisition document describes PMS5003 active stable-mode frames at about 2.3 seconds; the 30-second figure applies to the SCD41 low-power periodic mode, while the PMS5003 manual's 30-second figure concerns stabilization after waking. If PMS readings are intentionally sampled or aggregated every 30 seconds, the current detector cannot warm up: the 55-second baseline window holds at most two unique PM readings, fewer than the required ten. The 10-second freshness timeout also marks a 30-second reading stale before its next update, and the >10-second gap resets confirmation/recovery streaks. A 30-second per-sensor cadence therefore requires coordinated changes to history retention, freshness, baseline, and confirmation settings before it is usable.

## Data integrity and source handling

The implementation filters baseline values by `isUsableReading()`, finite value, recognized source, same source, metric-specific basic range, age, and timestamp uniqueness. Simulated and hardware state use separate channels. Missing fields with source `NONE`, stale current values, invalid values with a recognized source, and PM values above the configured standard-data maximum take separate result paths. There is no simulation-to-hardware fallback.

The `NONE`/invalid ambiguity described above is a confirmed defect caused by the current `Reading` contract. Out-of-range or non-finite results created through `makeReading()` lose their source and can be displayed as unavailable. This does not make them usable in the baseline, but it misstates why the value was excluded. The repair should preserve an explicit distinction between absent and rejected measurements and add tests through the shared helper rather than manually constructing only one invalid shape.

For a current invalid, stale, unavailable, or out-of-range PM reading, detector state is not advanced. On the next accepted timestamp, a gap beyond the stale timeout resets candidate/recovery streaks. A sustained event is retained internally across a gap, while current status becomes stale/unavailable; that is consistent with retaining last state without treating the gap as recovery. Tests should verify the transition back from these quality statuses, including no premature clearing or confirmation.

## Integration and Serial output

The main loop adds the current snapshot to history before calling the detector, and the detector excludes that current timestamp. Results are printed in a separate `Statistical deviations` line with units, current value, baseline median, source, direction, state, and candidate sample count. Simulated values are labeled `SIMULATED EXAMPLE`. Existing statistics and fixed threshold alert calls are unchanged.

The Serial formatter does not print `deviationScore`, although the result structure stores it. That is not a correctness defect, but it limits debugging. If added later, the score should be omitted when `MAD == 0` rather than printing `NAN` as if it were a meaningful score. The stale-kind defect can currently make the direction misleading even though the status itself is accurate.

## Host test quality

The saved Session 08 transcript has 91 `PASS` lines and `RESULT: ALL CHECKS PASSED (0 failed)` under GCC 16.2.0 with C++11 and `-Wall -Wextra -Werror`. The suite provides useful deterministic checks for empty and short histories, the exact age boundary, duplicate/current timestamp exclusion, zero/nonzero MAD, floor equality, directions, PM increases/decreases, confirmation/recovery timing, stale/missing/invalid/unrecognized readings, simulated/hardware separation, partial availability, long gaps, and rollover.

Passing results should be treated as software-fixture evidence only. Gaps in coverage include:

- An invalid/out-of-range/NaN `makeReading()` result with its source normalized to `NONE`; this would expose the unavailable-versus-invalid defect.
- A candidate followed by a >10-second gap and a normal sample; assert `NORMAL` has `kind == NONE` and no stale direction.
- Sustained high-to-low and low-to-high reversals, including the expected direction and transition policy.
- A gap while sustained, recovery after a stale/invalid interval, and invalid samples between candidates; verify candidate/recovery counters do not silently progress.
- A baseline just older than 55 seconds, not only the accepted exact boundary; stale-age equality and one millisecond beyond it.
- PM2.5 unchanged/ordinary variation, repeated identical PM timestamp, irregular frame intervals, delayed/missing frames, and equal value changes over different elapsed times.
- An isolated PM spike that immediately returns, a reversed candidate, recovery interrupted at the inner threshold, and continued trends that gradually shift the rolling baseline.
- Non-flat, contaminated baselines and robustness to one or more outliers; current principal fixtures are flat or deliberately simple.
- Both sides and exact boundaries for temperature and humidity sensitivity, and non-finite/edge values in historical samples.
- Explicit assertion that `AlertManager` output does not inherit anomaly states and that anomalies never acquire health/safety labels.
- Target-side stack and execution-time measurements once the exact ESP32 board/package is known.

The current suite has a repeated-reading test for CO2 but not for a repeated PM2.5 timestamp. Several new tests bundle multiple conditions into a single `expect`, so 91 passing lines are not 91 independent test processes or a measure of environmental validation.

## Critical issues and recommendations

### Confirmed defects

1. Preserve invalid-versus-unavailable provenance through `makeReading()` and detector classification. Add tests for actual helper-produced rejected readings.
2. Clear the stored anomaly kind when a non-sustained candidate is abandoned after a stale-sized gap, and test that normal Serial output has no leftover direction.
3. Define and implement the state transition for a sustained deviation that crosses to the opposite side of its frozen baseline; do not keep reporting the old direction for a reversed reading.

### Before hardware integration

1. Confirm that `pm25UgM3` means the PMS5003 standard-data field, and make that mapping explicit in the future adapter.
2. Decide sensor-specific cadence and coordinate it with `READING_STALE_AFTER_MS`, the ten-sample/55-second baseline, the 60-entry history, and confirmation/recovery. A 30-second cadence is incompatible with current settings.
3. Add the missing false-positive/false-negative and irregular-timing fixtures listed above; preserve strict compiler flags and all current tests.
4. Build for the identified Arduino-ESP32 board, inspect target `sizeof`/linker RAM, and measure stack/timing before enabling sustained classroom operation.
5. Collect actual module stability data and compare it against a suitable reference before tuning floors or treating the detector as a useful environmental indicator.

## Readiness decision

**Ready for continued host-side development, but not ready to rely on during physical integration until the three confirmed reporting/state defects are corrected.** It is also not ready for sensitivity claims: exact modules, PM2.5 field, acquisition modes, target memory use, and real-world noise behavior remain unverified. No ESP32-targeted compilation or physical hardware test has been performed.
