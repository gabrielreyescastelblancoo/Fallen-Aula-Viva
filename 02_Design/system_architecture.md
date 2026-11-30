# System architecture

The intended monitor works locally without Wi-Fi or a cloud service. The ESP32 validates sensor readings, tracks their freshness, and updates the display and status indicator. A real-time clock and microSD storage are optional and are not part of the current implementation.

The SCD41 measures CO₂ and also reports temperature and humidity. The BME280 supplies the displayed temperature, humidity, and pressure; SCD41 temperature and humidity remain separate diagnostic values. The PMS5003 estimates particle concentration. Its PM2.5 reading is not a CO₂ measurement. The ESP32 coordinates acquisition and status. An OLED and RGB indicator are planned; an RTC and microSD are optional.

```mermaid
flowchart LR
  subgraph Sensors
    CO2[SCD41\nCO2 / T / RH]
    ENV[BME280\nT / RH / pressure]
    PM[PMS5003\nparticle estimate]
  end
  BUS[I2C and UART acquisition] --> MCU[ESP32\nsequence and supervise]
  CO2 --> BUS
  ENV --> BUS
  PM --> BUS
  MCU --> CHECK[Validate values\nfreshness and errors]
  CHECK --> STATE[Status and alert rules\nconfigurable thresholds]
  CHECK --> DISPLAY[SSD1306 OLED\ndashboard / history / alert]
  STATE --> DISPLAY
  STATE --> LED[RGB indicator]
  CHECK --> STORE[Optional microSD CSV]
  CLOCK[Optional RTC] --> MCU
```

This diagram shows the target architecture, not a verified wiring diagram. PlatformIO firmware now contains SCD41 and BME280 acquisition, PMS5003 UART parsing, HTTP and BLE data paths, and a display manager. The separate legacy sketch contains the host-tested statistical and anomaly-detection modules. Neither code path has been validated on assembled hardware. The current storage implementation keeps history in RAM; microSD persistence is not implemented. Calendar time remains unavailable until a trusted clock is selected and set.

References: [Sensirion SCD41](https://sensirion.com/products/catalog/SCD41), [Bosch BME280 datasheet](https://www.bosch-sensortec.com/media/boschsensortec/downloads/datasheets/bst-bme280-ds002.pdf), [ESP32 datasheet](https://documentation.espressif.com/esp32_datasheet_en.html), [Plantower](https://www.plantower.com/en/).
