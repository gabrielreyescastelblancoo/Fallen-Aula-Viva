# AulaViva engineering consistency review

This is a document-level review of the legacy sketch and design notes at the time it was prepared. The active PlatformIO tree now contains SCD41/BME280 acquisition and PMS5003 UART parsing; those drivers have not been built successfully or tested on hardware. The findings below remain a review of the earlier documents and legacy sketch, not a current status report. See `../FINAL_DIGITAL_HANDOFF.md` for current build and KiCad results.

## Scope

This review compares the seven current design, research and software documents listed below. It identifies how their proposals fit together and what still needs a decision. The hardware is not confirmed or assembled, so the points below are document-level findings; they are not physical verification results.

Reviewed files:

- `02_Design/system_architecture.md`
- `02_Design/hardware_integration_plan.md`
- `02_Design/power_management_strategy.md`
- `02_Design/data_acquisition_strategy.md`
- `01_Research/power_budget_analysis.md`
- `03_Software/software_architecture.md`
- `01_Research/purchase_requirements.md`

## Findings

### 1. Measurement intervals and freshness

**The normal SCD41 proposal is consistent, but the optional low-power mode is not consistent with the current stale timeout.** The acquisition strategy proposes reading the SCD41 in normal periodic mode at its nominal five-second update and uses a 10-second stale-reading timeout. The power strategy also considers SCD41 low-power periodic mode, with updates approximately every 30 seconds. Under that mode, the existing 10-second timeout would label each reading stale before the next expected update. If low-power mode is chosen, the freshness window and alert behavior must be revised together and then checked against actual update timing. The five-minute single-shot option would require a separate decision and is already described as unsuitable for live alerts without evidence.

References: `02_Design/data_acquisition_strategy.md`, “Preliminary acquisition intervals” and “Missing, invalid, stale and delayed data”; `02_Design/power_management_strategy.md`, “Documented behavior and proposed decisions” and “Measurement cadence and wireless traffic”; `03_Software/software_architecture.md`, paragraph on `AlertManager` and stale readings. The cited SCD41 timing comes from the [Sensirion SCD4x datasheet](https://sensirion.com/media/documents/48C4B7FB/64C134E7/Sensirion_SCD4x_Datasheet.pdf).

**The software loop rates are not hardware sampling rates.** The current firmware configuration uses a one-second simulation cycle and a 500 ms display cycle, while the acquisition plan proposes a five-second combined history record and a dashboard refresh no faster than needed. These can coexist if the faster loop only checks state or draws simulated values; they should not cause cached hardware values to be timestamped as new samples. Hardware timestamps must be recorded when each sensor actually supplies a new sample.

References: `02_Design/data_acquisition_strategy.md`, “Preliminary acquisition intervals” and “Timestamps and validation”; `03_Software/software_architecture.md`, first and fifth paragraphs. No change to the current software timing is proposed by this review.

**The PMS5003 has a stream cadence, not a five-second polling interval.** The acquisition strategy correctly proposes continuously parsing valid UART frames, while the history can be assembled on a slower schedule. The integration plan describes the PMS5003 frame stream and validation. Keep those concepts separate: drain and validate incoming frames as they arrive, update the last valid PM value and its timestamp, and decide separately how often to store a combined snapshot. A fixed five-second loop must not leave UART bytes unread or refresh the PM timestamp without a new valid frame.

References: `02_Design/data_acquisition_strategy.md`, “Preliminary acquisition intervals” and “Timestamps and validation”; `02_Design/hardware_integration_plan.md`, “PMS5003 UART plan”; [Plantower PMS5003 V2.3 manual](https://cdn-shop.adafruit.com/product-files/3686/plantower-pms5003-manual_v2-3.pdf).

### 2. Software architecture and hardware design

**The architecture describes the intended hardware path, but the current software does not yet implement it.** The system diagram routes SCD41 and BME280 over I2C, PMS5003 over UART, then through validation and display/alert handling. The software architecture describes separate adapters and says `SensorManager` should initialize and poll them. It also explicitly says hardware mode currently leaves readings unavailable until adapters are implemented. The integration plan likewise calls the adapters placeholders. Thus the diagrams and module boundaries are compatible as a target design, but sensor acquisition is still a future implementation step; selecting hardware must precede pin and bus configuration.

References: `02_Design/system_architecture.md`, Mermaid diagram and note below it; `02_Design/hardware_integration_plan.md`, “Purpose and current status,” “I2C bus plan,” and “PMS5003 UART plan”; `03_Software/software_architecture.md`, second and third paragraphs; `01_Research/purchase_requirements.md`, component sections 1–5.

**The temperature and humidity source is aligned.** The software and acquisition plan select the BME280 for displayed temperature and relative humidity, keeping SCD41 temperature/humidity as diagnostics. The system architecture currently says both devices provide temperature and humidity, but does not specify which is canonical. That wording could be read as two interchangeable display sources. The architecture should adopt the existing BME280 display policy when it is next edited; this review leaves it unchanged.

References: `02_Design/data_acquisition_strategy.md`, “What each sensor contributes” and “Presenting the readings together”; `03_Software/software_architecture.md`, paragraph on `SensorManager`; `02_Design/system_architecture.md`, paragraph describing sensor roles; `01_Research/purchase_requirements.md`, “7. I2C sharing and compatibility checks.”

**Timestamps need to remain per measurement, even when history stores a combined snapshot.** Software data types support an elapsed-time timestamp and optional epoch time. The acquisition strategy requires each sensor's timestamp to reflect its actual update and warns that the latest values may have different sample times. The architecture picture and summary language do not show those per-field timestamps. Preserve independent timestamps and source tags in the implementation; otherwise stale data may look fresh when another sensor updates or a snapshot is written.

References: `02_Design/data_acquisition_strategy.md`, “Timestamps and validation” and “Presenting the readings together”; `03_Software/software_architecture.md`, “AppTypes.h…” paragraph; `02_Design/system_architecture.md`, diagram and note that date/time require a valid source.

### 3. Power choices that affect data acquisition

**Power saving must not silently change what the device can observe.** The power strategy proposes slower SCD41 operation, PMS5003 standby between sessions, display blanking, and possibly ESP32 sleep as future options. The acquisition plan says SCD41 low-power cadence reduces observation frequency, PMS5003 sleep creates a data gap and needs at least 30 seconds after wake before stable data, and the local alert path should remain independent of Wi-Fi. These are compatible only if the UI/history mark unavailable or settling periods and alert freshness rules match the selected mode. Keep the PMS5003 active during any session intended to capture continuous particle changes unless a deliberate gap is acceptable.

References: `02_Design/power_management_strategy.md`, “Expected operating modes,” “Measurement cadence and wireless traffic,” and “Possible future power improvements”; `02_Design/data_acquisition_strategy.md`, “Missing, invalid, stale and delayed data” and “Sampling and power management”; `02_Design/hardware_integration_plan.md`, “PMS5003 UART plan.”

**History retention is short unless snapshots are less frequent or persistent storage is added.** The software architecture says RAM history holds the latest 60 snapshots and is lost at reset. If the proposed five-second snapshot interval is used, that represents about five minutes of history (60 × 5 seconds), assuming one snapshot is stored at each interval. The system architecture includes a history screen and optional microSD, while software architecture says the microSD logger is only an interface and does not write files. Decide whether five minutes is enough for the intended classroom view, whether snapshot frequency/capacity should change, or whether persistent storage is needed. This is a design calculation, not measured runtime or storage behavior.

References: `03_Software/software_architecture.md`, `AlertManager` and `MeasurementHistory` paragraph; `02_Design/data_acquisition_strategy.md`, “Preliminary acquisition intervals”; `02_Design/system_architecture.md`, introductory paragraph and Mermaid diagram; `02_Design/power_management_strategy.md`, “Measurement cadence and wireless traffic.”

**Power budget values are inputs, not a selected supply.** The research document distinguishes chip/sensor values from full board/module loads and states the ESP32 DevKit and OLED contributions are not quantified. The power strategy appropriately leaves the supply unselected and identifies overlapping SCD41, PMS5003 and Wi-Fi loads. No single whole-system current or battery runtime can be concluded from the current information. In particular, whether SCD41 breakout power conversion can handle the cited sensor peak and how the ESP32 board powers external loads must be checked for the exact parts.

References: `01_Research/power_budget_analysis.md`, “Source-backed current figures,” “Rail and regulator implications,” “Information needed to complete the budget,” and “Current conclusion”; `02_Design/power_management_strategy.md`, “Current peaks that could overlap” and “Information required before choosing a battery or external supply”; `01_Research/purchase_requirements.md`, “6. Accessories and prototyping supplies.”

### 4. Decisions still open

The following are not contradictions; they are decisions that affect more than one document or software module:

1. **Acquisition profile:** choose normal or low-power SCD41 mode, the BME280 conversion/oversampling settings, and the PMS5003 active/standby policy. Then set per-sensor freshness limits, alert eligibility and history cadence as a coordinated configuration.
2. **History definition:** decide whether a history “sample” is a periodic combined snapshot or an event record for each independent sensor update; decide whether 60 entries and the resulting approximately five-minute view are adequate. Define how missing fields and different sample ages appear in a record.
3. **PMS5003 value:** the Session 10 parser now selects Data2, the manual's CF=1 standard PM2.5 field, and returns µg/m³. The physical module must still be checked against the V2.3 manual, and the future UART adapter, display and storage must preserve the same field meaning and units.
4. **Clock policy:** no RTC or other trusted time source is selected. Until one is chosen and set, timestamps can represent time since ESP32 startup but cannot support calendar date/time. Decide whether the optional DS3231 is needed for classroom records and how time is set after power loss.
5. **Wireless and storage policy:** Wi-Fi is optional and local monitoring must continue without it. Define whether wireless is in scope, its transmission cadence, and whether records are buffered or persisted. The microSD path is optional and not implemented; the history screen's retention expectation should be set before choosing a logging design.
6. **Threshold and alert behavior:** project warning/high thresholds are configurable and are not universal health or safety limits. Confirm metric-specific defaults, severity precedence and what a stale channel does to the overall status once hardware freshness windows are selected.
7. **Displayed sensor health:** decide the compact status convention for devices that are initializing, warming after wake, unavailable, invalid or stale. The acquisition plan names these states, but the screen design needs to fit the selected OLED geometry.

References: `02_Design/data_acquisition_strategy.md`, “Preliminary acquisition intervals,” “Missing, invalid, stale and delayed data,” “Presenting the readings together,” and “Sampling and power management”; `02_Design/power_management_strategy.md`, “Expected operating modes” and “Measurement cadence and wireless traffic”; `03_Software/software_architecture.md`, `AlertManager`, timestamp and storage paragraphs; `02_Design/system_architecture.md`, optional RTC/microSD description; `01_Research/purchase_requirements.md`, sections 4, 5 and 7.

### 5. Requirements to finalize after the modules are identified

Before wiring or enabling hardware adapters, record the exact purchased or otherwise available part and verify its matching documentation:

- **ESP32 board:** board and chip/module variant, revision, schematic, exposed and restricted pins, USB/power path, regulator limits, Arduino board definition, and available I2C/UART resources. Only then assign pins and finalize the firmware target.
- **SCD41 breakout:** confirm bare sensor versus breakout, supply input and regulator, I2C pull-up voltage, peak-current support, address, orientation and airflow. Select its measurement mode and align the freshness timeout.
- **BME280 breakout:** confirm it is BME280 rather than BMP280; document supply and logic levels, pull-up arrangement, address and module current. Choose interface and measurement configuration.
- **PMS5003:** confirm model/revision against the V2.3 manual, carrier circuitry, connector key/pinout/cable, supply capability, UART logic and command needs. The parser selects Data2 standard PM2.5; confirm the module mapping and decide continuous-active versus session-based use and how to mark wake/settling time.
- **OLED module:** confirm controller, resolution, I2C or SPI interface, address, power/logic behavior, pull-ups, connector and current under intended content. Update display dimensions and status layout accordingly.
- **Power distribution:** identify the actual source and rails, module current and peak limits, regulator behavior, startup/inrush, wiring/connectors and voltage drop. Establish common ground for communicating devices on separate supplies; do not tie positive rails together without a documented design.
- **System timing and logging:** after sensor behavior is confirmed, set acquisition intervals, per-value stale windows, combined-history interval/capacity, wall-clock source and optional storage/transmission cadence. Validate them with recorded data before treating them as settled design settings.

References: `02_Design/hardware_integration_plan.md`, “Information to confirm from physical modules”; `01_Research/purchase_requirements.md`, sections 1–7 and “Pre-order checklist”; `01_Research/power_budget_analysis.md`, “Information needed to complete the budget”; `03_Software/software_architecture.md`, adapter and timestamp paragraphs.

## Review conclusion

The documents share a coherent local-first design and do not establish a final hardware configuration. The clearest timing issue is conditional: the proposed 10-second stale timeout fits the proposed five-second SCD41 periodic mode, but not the optional approximately 30-second low-power mode. The principal software gap is also stated consistently: hardware adapters and persistent logging are not yet implemented. Before firmware integration, settle the acquisition mode, per-sensor freshness policy, history meaning/retention and exact module details; then update configuration and wiring plans against those confirmed parts.

No existing document or software file was changed for this review. No hardware verification is claimed.
