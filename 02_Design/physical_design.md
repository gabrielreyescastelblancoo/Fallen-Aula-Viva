# Enclosure concept

The enclosure is intended to be a compact upright unit that sits securely on a desk and can be carried between classrooms. A wide base or feet should prevent tipping. The display may sit on an angled front panel, with a grip on the side or top. Dimensions remain open until the boards, power source, and sensor clearances are confirmed.

Air needs to reach the sensors, so the enclosure should not be sealed. Give the PMS5003 a clear inlet and outlet, and avoid directing its exhaust back into its inlet. Keep sensor openings away from the warm ESP32 regulator and battery. The sensors should sample room air rather than a pocket of warm air inside the case. The OLED and status LED should be easy to see. USB or power access should remain reachable, and cables should be secured without blocking airflow.


FRONT                                  SIDE / AIR PATH
┌──────────────────────┐               room air → [inlet grille]
│  status ●            │                         ┌──────────┐
│ ┌──────────────────┐ │                         │ sensors  │ → outlet
│ │ CO2 / PM2.5      │ │                         ├──────────┤
│ │ T / RH / status  │ │                         │ ESP32 +  │ USB access
│ └──────────────────┘ │                         │ power    │
│  ventilated intake   │                         └────┬─────┘
└───────┬──────────────┘                           stable base
        └── non-slip feet


This drawing only shows the idea. Openings and sensor positions will need to be adjusted to the actual PMS5003 airflow path and the chosen parts. A prototype should be checked for heat and airflow before anyone treats its readings as representative.

References: [Sensirion SCD41 documentation](https://sensirion.com/products/catalog/SCD41), [Plantower documentation](https://www.plantower.com/en/).
