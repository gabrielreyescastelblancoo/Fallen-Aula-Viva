# BME280 research

The Bosch BME280 measures temperature, relative humidity and air pressure. It converts readings from its sensing elements and applies factory calibration data. For AulaViva, temperature and humidity provide context alongside the CO2 and particle readings; pressure is optional.

The chip supports I2C and SPI. Bosch lists VDD from 1.71 to 3.6 V and VDDIO from 1.2 to 3.6 V. A breakout may add a regulator or level shifting, but this varies by board. Check its schematic before connecting it. I2C addresses are commonly 0x76 or 0x77, depending on the SDO connection. Confirm the device is a BME280: the BMP280 does not measure humidity.

Airflow and nearby heat can affect the temperature reading, so the sensor should be kept away from warm electronics. [Bosch BME280 datasheet](https://www.bosch-sensortec.com/media/boschsensortec/downloads/datasheets/bst-bme280-ds002.pdf).
