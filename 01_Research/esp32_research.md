# ESP32 research

The ESP32 is the planned controller for AulaViva. It would read the sensors, check whether readings are usable, update the display and indicator, and eventually send records to storage. The family includes different chips and development boards, so the exact board is still to be identified.

**Session 11 update:** a commercial DevKit is no longer the assumed project controller. The funding brief calls for AulaViva's own ESP32-based PCB. The DevKit references below remain background for ESP32 interfaces and are not a purchase recommendation. A WROOM module on the custom PCB is only a candidate pending written Fallen approval.

ESP32 GPIO uses 3.3 V logic. Do not connect a possible 5 V signal directly to a GPIO. The current PlatformIO firmware and custom PCB assign GPIO 21/22 to I2C and GPIO 17/16 to the PMS5003 UART. Verify these assignments against the exact board, module, and peripheral revisions before assembly; pin restrictions and electrical behavior vary by board. The supply must support the board and attached modules, including current peaks. Communicating devices on separate supplies need a shared ground.

The planned connections are I2C for compatible sensors/display, UART for the PMS5003, and SPI if microSD is added. Sources: [Espressif DevKitC-1 documentation](https://docs.espressif.com/projects/arduino-esp32/en/latest/boards/ESP32-DevKitC-1.html), [ESP-IDF GPIO reference](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-reference/peripherals/gpio.html). These references describe particular products; check the selected board's own documentation before wiring.
