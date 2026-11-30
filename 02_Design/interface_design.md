# OLED screen plan

The screen sketches assume a monochrome 128×64 SSD1306. That size is only a planning assumption; confirm the actual display before implementing the layout. Dashes mean no valid reading. Example screens below do not contain measurements.

Main screen:
```text
AULAVIVA       READY
CO2      ---- ppm
PM2.5    ---- ug/m3
TEMP     --.- C   RH -- %
TIME unavailable
```

Keep the units beside each value. Show `SIMULATION - NOT REAL` while example values are in use. When the sensors are added, show missing or stale readings clearly rather than reusing old values without an indication. CO2 and PM2.5 should remain separate.

History screen:
```text
HISTORY
CO2 latest  ---- ppm
PM2.5 latest ---- ug/m3
No saved samples
Time unavailable
```

Once a working logger exists, the screen could show a recent range or trend and state the time window. Do not call history persistent unless the data is actually saved. Show a date and time only when a valid clock is available.

Alert screen:
```text
WARNING
CO2 above project setting
Check ventilation
PM2.5: no alert
```

Messages should name the reading and explain the status in plain language. Project thresholds are adjustable demonstration settings, not universal health limits. CO2 is not a virus detector. The LED can repeat the alert, but the screen should still explain it.

A button or timed screen rotation can be chosen when the enclosure controls are known. Keep the display readable and avoid packing too much text onto it. [SSD1306 datasheet](https://cdn-shop.adafruit.com/datasheets/SSD1306.pdf).
