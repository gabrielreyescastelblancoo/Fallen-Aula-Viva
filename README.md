# AulaViva

AulaViva is a project I'm making to monitor air quality and environmental conditions in indoor spaces. The idea is to have a small station that collects information from different sensors and shows it on a screen and a web dashboard.

I'm using an ESP32 for the project, with Wi-Fi and Bluetooth connectivity planned so the readings can be accessed from other devices.

The project includes a custom PCB, firmware, a dashboard, and the documentation behind the design.
<img width="685" height="538" alt="Captura de pantalla 2026-11-18 173411" src="https://github.com/user-attachments/assets/0129b022-70bd-454d-b88d-6db3334006de" />
<img width="988" height="765" alt="Captura de pantalla 2026-11-18 032527" src="https://github.com/user-attachments/assets/e83823bd-79f0-4710-8a09-b0f0d3f8ddd2" />
<img width="1214" height="593" alt="Captura de pantalla 2026-11-18 173419" src="https://github.com/user-attachments/assets/2da75ca3-00c9-4801-8681-0aadb81e9979" />
<img width="1599" height="632" alt="Captura de pantalla 2026-11-18 173359" src="https://github.com/user-attachments/assets/88736feb-5702-407f-a43c-fce308b44739" />
<img width="785" height="409" alt="Captura de pantalla 2026-11-18 173332" src="https://github.com/user-attachments/assets/cb8d40e8-b135-4b9a-b995-b0b00432de71" />

## What it does

- Measures CO₂ levels using an SCD41 sensor.
- Reads temperature and humidity using a BME280.
- Reads particulate matter using a PMS5003.
- Shows environmental information through a display and a web dashboard.
- Includes Wi-Fi and Bluetooth communication in the firmware.
- Has a custom PCB designed in KiCad.

The goal is to keep everything in one place instead of having to check different sensors separately.

## Why I started this

I wanted to make something that could help people understand the air around them, especially in places like classrooms where people spend several hours every day.

I also wanted to learn more about electronics, PCB design, programming and how all these parts work together in a real project.

AulaViva has grown quite a bit from the original idea. I've been working on the circuit, the PCB, the firmware and the dashboard separately, and now I'm putting everything together.

## Hardware and PCB

I designed a custom PCB in KiCad around the ESP32. It includes the connections for the sensors, USB-C programming, a USB-to-serial chip, power circuitry and other interfaces.

The current PCB design has passed its latest ERC and DRC checks with no reported violations.

The hardware has not been assembled yet, so the board and sensor connections still need to be tested physically.

<img width="538" height="490" alt="Captura de pantalla 2026-11-22 105004" src="https://github.com/user-attachments/assets/99076631-94c3-4481-b79d-f00a1b859b52" />
<img width="1599" height="899" alt="Captura de pantalla 2026-11-22 161804" src="https://github.com/user-attachments/assets/bdd37e8f-8596-4954-a167-7c804d6f70f2" />
<img width="1599" height="899" alt="Captura de pantalla 2026-11-20 233002" src="https://github.com/user-attachments/assets/d4945353-83d6-4c92-b534-0dc7cdbcdeea" />
<img width="1599" height="899" alt="Captura de pantalla 2026-11-20 163820" src="https://github.com/user-attachments/assets/54f16685-a4ef-4d17-9d97-9297bc2ac526" />


## Firmware

The firmware is written in C++ using PlatformIO and the Arduino framework.

I've been working on sensor readings, data handling, alerts, the display, and communication with other devices.

There are still some things to finish here. The latest build attempt ran into a PlatformIO problem on my Windows computer before compilation started, so I haven't confirmed a successful build of the active ESP32 firmware yet.
<img width="1599" height="899" alt="Captura de pantalla 2026-11-24 213400" src="https://github.com/user-attachments/assets/d181d7eb-f07c-416c-9189-20c724d20731" />
<img width="1599" height="899" alt="Captura de pantalla 2026-11-19 190019" src="https://github.com/user-attachments/assets/a721f72b-71a0-4d89-8f7c-d976d2141af2" />
<img width="1599" height="899" alt="Captura de pantalla 2026-11-19 125656" src="https://github.com/user-attachments/assets/c76eddf4-5564-459e-a016-16e571cc0f85" />
<img width="1599" height="899" alt="Captura de pantalla 2026-11-21 230015" src="https://github.com/user-attachments/assets/981c922b-6937-447b-9c18-54329035c4bc" />

## Dashboard

I also made a web dashboard using HTML, CSS and JavaScript.

The idea is to have a simple way to see the measurements collected by the station without having to connect directly to the sensors.

The dashboard and its API have software tests, but the complete connection to the physical device still needs to be tested.
<img width="1328" height="521" alt="Captura de pantalla 2026-11-23 143538" src="https://github.com/user-attachments/assets/602cb2ed-07db-4957-94cb-eadfa1e312fc" />


## Tests

I've written tests for some of the software while developing the project.

As of November 29, 2026:
- 112 host C++ checks passed.
- 9 dashboard API tests passed.
- The dashboard JavaScript syntax check passed.

These tests cover parts of the software, not the physical sensors or the complete ESP32 firmware.
<img width="1599" height="899" alt="Captura de pantalla 2026-11-24 095938" src="https://github.com/user-attachments/assets/104c3d4a-4397-4de1-ba01-d684a4638321" />
<img width="1599" height="898" alt="Captura de pantalla 2026-11-24 095344" src="https://github.com/user-attachments/assets/706b45bb-4d24-421e-9776-a5e8258e8a49" />
<img width="1343" height="616" alt="Captura de pantalla 2026-11-22 161510" src="https://github.com/user-attachments/assets/74a0790b-1791-4a40-aeb1-b10d009a890f" />

## Project folders

- `01_Research` — Research about the components and power.
- `02_Design` — Project plans and system design.
- `03_Software` — Firmware and dashboard.
- `04_Hardware` — PCB and hardware files.
- `04_Testing` — Test procedures and results.
- `documentation` — Notes and development records.
- `tests` — Software tests.
<img width="820" height="668" alt="Captura de pantalla 2026-11-30 000109" src="https://github.com/user-attachments/assets/2b6777ee-d9c5-4d19-984e-5a27071bc67d" />
<img width="814" height="653" alt="Captura de pantalla 2026-11-30 000154" src="https://github.com/user-attachments/assets/39705371-57b3-441a-b639-cfe8dafb43af" />

## License

This project is licensed under the MIT License. See [LICENSE](LICENSE).
