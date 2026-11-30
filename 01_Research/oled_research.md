# SSD1306 OLED research

The SSD1306 is a controller used in small monochrome OLED displays. Modules are commonly sold with I2C or SPI interfaces and different display dimensions. For AulaViva, a display can show current readings and explain alerts, but its small area means the screen should stay simple.

The controller's electrical limits do not automatically describe the complete display module. Regulators, pull-ups and wiring differ between breakouts. Check the module documentation before choosing its supply voltage or connecting it to the ESP32. I2C addresses are often 0x3C or 0x3D, but confirm the selected module.

Sources: [SSD1306 datasheet](https://cdn-shop.adafruit.com/datasheets/SSD1306.pdf), [Adafruit SSD1306 library](https://github.com/adafruit/Adafruit_SSD1306).
