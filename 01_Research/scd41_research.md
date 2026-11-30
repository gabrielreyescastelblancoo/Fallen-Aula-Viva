# SCD41 research

The Sensirion SCD41 measures CO2 and also reports temperature and relative humidity. Its photoacoustic NDIR method uses modulated infrared light. CO2 absorbs some of that light, producing pressure changes that the sensor detects. This is a measurement of CO2 concentration; it does not detect viruses or measure infection risk. In AulaViva, CO2 can help students discuss ventilation and occupancy.

The sensor communicates over I2C. Sensirion specifies a supply range of 2.4–5.5 V for the sensor itself, but that does not establish what voltage a breakout board uses on its I2C pull-ups. Check the breakout schematic. Sensirion lists periodic-mode average current around 15 mA at 3.3 V or 11 mA at 5 V, a minimum sampling interval of 5 s, and a response time around 60 s. These figures describe the sensor and must be checked against the chosen module and current datasheet.

Air movement, placement, temperature, humidity and calibration affect readings. The bare SMD sensor is not a plug-in module. [SCD41 product page and datasheet](https://sensirion.com/products/catalog/SCD41); [Sensirion CO2 sensor overview](https://sensirion.com/media/documents/FBFDBE42/686D08CC/SE_Bro_CO2_Sensors_EN-web_250708.pdf).
