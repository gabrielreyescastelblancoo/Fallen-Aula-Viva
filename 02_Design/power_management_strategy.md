# AulaViva preliminary power-management strategy

## Scope and status

This document proposes how AulaViva could manage power while monitoring classroom conditions. It uses the current integration plan and power-budget analysis as its baseline. The ESP32 board, sensor breakouts, OLED module and power source are not confirmed, and there is no assembled device. The modes and tests below are design proposals, not implemented or physically tested behavior.

The aim is to reduce avoidable processor, radio and display activity while preserving enough sensor data to follow changes in a classroom. Any slower sampling or sensor sleep schedule must be checked against the project's intended time resolution before adoption. No battery size, operating runtime, GPIO assignment or final power supply is selected here.

## Documented behavior and proposed decisions

| Device | Documented behavior relevant to power | Proposed AulaViva use |
|---|---|---|
| ESP32 SoC | For the classic ESP32, Espressif documents active, modem-sleep, light-sleep, deep-sleep and hibernation modes. When Wi-Fi is enabled, the SoC switches between active and modem-sleep states. Datasheet currents are for the SoC and specified conditions, not an entire DevKit board. | Leave Wi-Fi disabled during ordinary local monitoring unless wireless is needed. Consider sleep states only after checking whether the exact board and sensors can preserve the required sampling and timing. Keep board overhead out of chip-only estimates. |
| SCD41 | Sensirion documents periodic measurements every 5 seconds, low-power periodic measurements with an approximately 30-second update interval, and SCD41 single-shot operation. At 3.3 V, the datasheet lists typical average currents of 15 mA for normal periodic mode, 3.2 mA for low-power periodic mode, and 0.45 mA for single-shot mode at one measurement every five minutes. These rates have different update cadences and are sensor-level values. | Start with a documented periodic mode during initial integration. Consider 30-second low-power periodic mode only if its cadence supports the monitoring question and readings are checked under classroom-like changes. Do not select five-minute single-shot mode for live alerts without evidence that the slower updates are acceptable. |
| BME280 | Bosch's chip current depends on enabled measurements and configuration; the datasheet gives 3.6 µA typical at 1 Hz for humidity, pressure and temperature. This is not a breakout-board current. | Measure only as often as the display/history needs and choose oversampling and mode after confirming the module. Do not reduce sampling so far that short classroom changes of interest disappear. |
| PMS5003 | The Plantower V2.3 manual lists up to 100 mA active and up to 200 µA standby. It describes automatic active output intervals around 2.3 seconds in stable mode and 200–800 ms in fast mode. The manual says to allow at least 30 seconds after waking from sleep before relying on stable data. | Keep the fan running during a monitoring session initially. Sleep can be considered between sessions or during known gaps, with the wake-up and settling period treated as unavailable data. Validate both power savings and the effect on recorded particle trends before scheduling sleep within a session. |
| SSD1306 OLED module | The SSD1306 controller supports display-off and contrast controls, but module circuitry and supply use vary. Adafruit reports about 20 mA average for the specific monochrome OLED modules in its guide, with consumption depending partly on how much of the screen is lit. That is not a generic module rating. | Update the visible interface only when readings or status change enough to require a redraw. Consider dimming or blanking the display after inactivity while leaving sensing and alerts active, if the exact module supports this and readability is retained. |

## Expected operating modes

The component activity below describes the intended behavior, not final timing or wiring. Firmware intervals remain configuration decisions until the sensor models, classroom use and measured current are known.

| Mode | Expected components and activity | Power considerations |
|---|---|---|
| **Startup** | ESP32 boots and initializes its software. The I2C bus is checked, then the SCD41, BME280 and display are initialized independently. The PMS5003 starts or is found already active, and its UART parser waits for valid frames. Wi-Fi remains off unless a future configuration explicitly requires it. | Regulators and capacitors may draw startup/inrush current. Sensor initialization, an SCD41 measurement event, the PMS5003 fan and a board power LED can overlap. If wireless is enabled at boot, association or scanning can add radio activity. The exact startup current is unknown. A staggered software initialization is a possible way to avoid unnecessary overlapping work, but will not remove the PMS5003's active load if it is already running. |
| **Normal environmental monitoring** | ESP32 validates and timestamps available readings. SCD41 operates in the selected periodic mode; BME280 supplies the planned display temperature and humidity; PMS5003 streams particle frames while active. The display and alert logic use the latest valid data. Wi-Fi stays disabled in the local-first mode. | Sensor update intervals differ. Do not poll or redraw faster than new data arrives merely because the main loop runs quickly. Keep each reading's age and source visible to the software so a longer interval is not mistaken for a fresh measurement. |
| **Wi-Fi transmission** | Sensors continue their configured acquisition. The ESP32 radio connects, transmits a queued record or update, then returns to its planned non-transmitting state. Display and alerts continue to use local readings. | Radio transmission can create high current demand on the ESP32 SoC supply. Sending records in batches may reduce how often the radio wakes, but a batch may take longer or require more airtime; actual average and peak current depend on connection, signal, data rate and traffic. Do not delay local alerts while waiting for transmission. |
| **Display update** | ESP32 updates the dashboard, history or alert screen after a reading/status change or user action. Sensors continue independently. | OLED current depends on module design and displayed pixels. Less frequent redraws can reduce processor and bus activity, but do not necessarily reduce panel current while the same pixels remain illuminated. Dimming or turning the panel off may save more, but must be checked on the selected module. |
| **Idle or reduced activity** | During a quiet monitoring period, the ESP32 can avoid unnecessary calculations and radio use, the display may dim or blank, and sensor sampling may use a slower documented cadence if it still answers the monitoring question. During a true no-monitoring period, the PMS5003 may enter standby and the ESP32 may use a supported sleep mode. | Distinguish “quiet monitoring” from “monitoring paused.” If the SCD41 or PMS5003 is asleep, the device cannot provide continuous readings from that sensor. PMS5003 wake-up needs at least 30 seconds before stable data according to its manual. Deep sleep may also require sensor reinitialization and can lose uninterrupted history/timing unless separately handled. External sensors left powered continue drawing current while the ESP32 sleeps. |

## Current peaks that could overlap

Potential overlap is a design concern, not a claim that these events have been measured together.

| Load | Source-backed value or condition | Why it matters |
|---|---|---|
| Classic ESP32 Wi-Fi transmit | Espressif lists typical SoC current of 180–240 mA for several RF transmit modes at 3.3 V and specified power/rate conditions. | A transmit burst could overlap with sensor peaks or board activity. This is a SoC figure, not DevKit input current. |
| SCD41 measurement | At sensor VDD 3.3 V, Sensirion lists 175 mA typical and 205 mA maximum peak; at 5 V it lists 115 mA typical and 137 mA maximum. | A supply sized only for its average current may dip during a peak. Module regulator behavior is unknown. |
| PMS5003 active operation | Plantower specifies up to 100 mA active at its 5 V sensor supply. | The fan load may be present continuously during monitoring and can coincide with MCU/radio activity. |
| OLED and board overhead | Adafruit's documented module example averages about 20 mA at 3.3 V; ESP32 DevKit current and the actual OLED's peak are unquantified. | Pixel content, board LEDs, USB-to-UART circuitry and regulators add load that is absent from chip-only arithmetic. |
| Startup/inrush | No whole-device startup figure is published or measured for the unknown modules. | Charging input capacitors and starting regulators can create a transient separate from normal operating current. |

Do not add currents from different voltage rails as though they were one rail's current. If loads share a source through different regulators, calculate source-side demand from the selected conversion topology and efficiency, then verify it under concurrent operation. The SCD41 peak, ESP32 radio state and PMS5003 active ceiling have not been characterized for simultaneous timing; design for plausible overlap and measure the assembled system later.

## Measurement cadence and wireless traffic

The SCD41's documented normal periodic mode updates every 5 seconds. Its low-power periodic mode updates approximately every 30 seconds; the datasheet reports lower average current in that mode. The longer interval means fewer observations of rapid changes. Because AulaViva is intended to show how classroom conditions change over time, the interval should be selected from the observation goal and validated response, not from current reduction alone.

The BME280's measurement configuration can also affect current. A slower interval or lower oversampling may reduce work, but the sensor's module current and needed temperature/humidity detail must be checked. The display should use the newest available readings without making them appear newer than they are.

The PMS5003 produces frames at a cadence determined by its own stable/fast behavior. It is not simply a sensor that can be polled at any arbitrary interval. Sleeping it can save sensor power, but its manual requires at least 30 seconds after wake for stable data. Treat this as a gap and settling period in the history and user interface.

Wi-Fi frequency affects both energy and observation timing. More frequent connection, scanning and transmission increases active radio time; infrequent batching can reduce radio wake-ups but must not delay alerts or lose records if the link is unavailable. A future implementation should keep the local measurement and alert path independent, buffer records locally, and transmit only at a configurable cadence. No cadence is set here because network scope and storage behavior are undecided.

## Possible future power improvements

These are candidates to test, not current firmware features:

1. Keep Wi-Fi disabled during ordinary local operation and send data only when a wireless feature is actually needed.
2. Batch non-urgent wireless records, while leaving urgent local alerts immediate and retaining data locally if transmission fails.
3. Use the SCD41's low-power periodic mode only if approximately 30-second updates preserve the intended classroom trends and alerts.
4. Adjust BME280 conversion rate and oversampling to the needed environmental detail after checking Bosch's configuration guidance and the selected breakout.
5. Keep the PMS5003 active while collecting a continuous classroom record; consider standby only between sessions or for gaps that can be clearly marked and do not erase important changes.
6. Reduce OLED brightness or blank the screen after a chosen idle period if the module supports it; keep sensors and alerts running and restore the screen on an alert or user interaction.
7. Avoid unnecessary redraws, serial logging and repeated I2C transactions while retaining data-ready checks and stale-reading detection.
8. Consider ESP32 modem/light/deep sleep only after verifying the exact SoC, board, wake sources, sensor power behavior and need for continuous sampling. ESP32 sleep does not automatically shut off external sensor modules.
9. Choose an efficient regulator and power distribution only after identifying the exact modules and measuring the complete load. Do not trade signal integrity, sensor warm-up or representative airflow for a lower current figure.

## Information required before choosing a battery or external supply

- Exact ESP32 board and module/SoC variant, input connector, power path, regulator rating and current draw with wireless disabled and in the intended Wi-Fi workload.
- Exact SCD41, BME280, PMS5003 and OLED modules, including their regulators, active/standby behavior, signal levels and supply pins.
- Required voltage rails, regulator efficiency over the expected load, startup/inrush behavior, current peaks and allowable ripple at each module.
- Intended monitoring duration, sampling modes, display brightness/activity, wireless cadence and whether operation must continue during network outages.
- Whether the station should monitor continuously while portable or can pause measurement between classroom visits. A battery/runtime calculation needs a defined duty cycle and usable energy requirement.
- Battery chemistry and protection requirements, charging method, connector, enclosure space, temperature conditions and safe charging arrangements if battery operation is chosen.
- Cable length, voltage drop, common-ground plan for separate supplies, and measured voltage at the modules under concurrent load.
- Any power requirements or constraints imposed by the classroom or school.

Until these details are confirmed, keep the external supply and battery unselected. A datasheet sensor current is not the total device draw, and a nominal USB or 5 V label is not enough to specify source current capacity.

## Future validation plan

No tests have been performed. After the exact hardware is acquired and identified:

1. Record each module's model/revision and read its matching schematic or manual. Verify rail and signal limits before wiring.
2. Measure ESP32 board input current and rail voltage with all sensors disconnected during boot, local idle, monitoring, Wi-Fi receive/scan and representative transmissions. Keep the measurement at the real board input for source sizing; identify whether board peripherals remain included.
3. Measure each device separately in its intended modes: SCD41 normal and low-power periodic modes; BME280 selected conversion settings; PMS5003 active and standby, including post-wake settling; OLED blank, normal dashboard and a high-lit-pixel screen.
4. Capture average and transient current separately. Use an appropriate meter/power analyzer for average load and a current probe or shunt/oscilloscope with adequate bandwidth for peaks and startup. Record the equipment and measurement point.
5. Test potential overlap: boot and sensor startup, PMS5003 active plus SCD41 measurement, OLED update plus radio transmission, and a complete monitoring cycle. Watch for rail droop, resets, brownouts, invalid or stale readings and missed frames.
6. Compare normal and reduced-activity modes over the same controlled interval. Check whether slower sensor updates still show the changes AulaViva is intended to teach; record any gaps introduced by standby or sleep.
7. Record measured results, test conditions, firmware configuration and failures in the testing documentation. Only then update the power budget and choose a supply or battery.

## References

- [Sensirion SCD4x datasheet](https://sensirion.com/media/documents/48C4B7FB/64C134E7/Sensirion_SCD4x_Datasheet.pdf) — standard and low-power periodic modes, single-shot mode, update intervals and sensor currents.
- [Bosch BME280 datasheet](https://www.bosch-sensortec.com/media/boschsensortec/downloads/datasheets/bst-bme280-ds002.pdf) — measurement modes, configuration and chip current.
- [Plantower PMS5003 V2.3 manual hosted by Adafruit](https://cdn-shop.adafruit.com/product-files/3686/plantower-pms5003-manual_v2-3.pdf) — active/standby current, frame cadence, sleep control and wake stabilization.
- [Espressif ESP32 Series datasheet](https://documentation.espressif.com/esp32_datasheet_en.html) — classic ESP32 RF and low-power modes; chip figures do not define DevKit board consumption.
- [Espressif ESP32-DevKitC V4 guide](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32/esp32-devkitc/user_guide.html) and [ESP32-DevKitC-1 reference](https://docs.espressif.com/projects/arduino-esp32/en/latest/boards/ESP32-DevKitC-1.html) — examples of board-specific components and power inputs; neither establishes AulaViva's exact board.
- [Adafruit monochrome OLED module guidance](https://learn.adafruit.com/monochrome-oled-breakouts) and [SSD1306 controller datasheet](https://cdn-shop.adafruit.com/datasheets/SSD1306.pdf) — module-specific power notes and controller features.
- [Texas Instruments, Managing Inrush Current](https://www.ti.com/lit/an/slva670a/slva670a.pdf) — startup current caused by charging load capacitance.
