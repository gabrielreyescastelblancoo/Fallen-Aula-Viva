# PART A session record

## What this session produced
The project folder was reviewed and found to contain an initial README and five component research notes. The notes were expanded, and the README was updated. This session also produced the system diagram, connection plan, enclosure concept and OLED screen sketches. These are planning documents only. No parts were confirmed, assembled or tested.

## Decisions in the design
The monitor is planned to work locally without depending on Wi-Fi. Compatible SCD41, BME280 and OLED modules may share I2C if their addresses, pull-ups and board details allow it. The PMS5003 is planned for a separate UART connection. The ESP32 GPIO is treated as 3.3 V logic, so a possible 5 V signal must not be connected directly. The enclosure needs open airflow around the sensors and separation from warm electronics. CO2 and PM2.5 stay distinct in the interface. Alert settings are project choices, not universal health limits. RTC and microSD remain optional.

## What still needs checking
The exact ESP32 board and pinout are unknown. The planned parts have not been confirmed as owned. Breakout models and schematics, PMS5003 connector and UART levels, OLED size and interface, LED wiring, power source, time source, storage choice, enclosure dimensions and alert settings all need review.

## Topics to understand before building
CO2 is a gas concentration; PM2.5 is an estimate of particle mass. The SCD41 uses photoacoustic NDIR and does not detect viruses. Supply voltage and signal voltage are separate issues, so breakout schematics matter. I2C shares two signal wires and needs suitable pull-ups and unique addresses. UART sends serial data between devices, with TX/RX connections checked against the module documentation. Airflow and heat affect sensor readings. A history view needs stored or accumulated samples, and a clock is needed for valid date/time.

## Before moving to firmware
Review the design documents and identify the candidate board and modules from their labels or product pages. Check their manuals and electrical interfaces before choosing pins or connecting anything. No hardware testing is claimed in this record.

Sources are linked in the component research and design documents.
