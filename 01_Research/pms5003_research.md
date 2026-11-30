# PMS5003 research

The Plantower PMS5003 draws air through a sensing chamber and estimates particle concentration from light scattered by particles. AulaViva would use its PM2.5 output. This is different from the SCD41's CO2 measurement: one estimates particles, the other measures a gas.

The PMS5003 uses UART. The exact supply, current draw, connector pinout, serial settings and signal voltage need confirmation from the manual for the actual unit. A 5 V supply rating does not mean its UART signals are 5 V tolerant at the ESP32. If a signal is above the ESP32's permitted input level, an appropriate interface will be needed after checking the specifications.

The sensor needs an unobstructed inlet and outlet. Particle type, humidity and placement affect its estimates, so it should not be treated as a reference instrument without validation. [Plantower documentation portal](https://www.plantower.com/en/).
