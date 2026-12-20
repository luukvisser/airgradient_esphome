# Display pages

The `display_sh1106_multi_page` package drives an SH1106 128×64 OLED. Ten pages are
selectable via the **Display Page** dropdown in Home Assistant or the web UI, plus a
boot page shown automatically at startup.

## Pages

| Page                            | Looks like                                                                                                  | Shows                                                                   |
| ------------------------------- | ----------------------------------------------------------------------------------------------------------- | ----------------------------------------------------------------------- |
| **AirGradient Default ★**       | <img src="images/display/airgradient-default.png" alt="AirGradient Default page" width="276">               | Temperature, humidity, CO₂, PM2.5, VOC and NOx                          |
| **AirGradient Default (Clock)** | <img src="images/display/airgradient-default-clock.png" alt="AirGradient Default (Clock) page" width="276"> | The same, with a clock instead of humidity and humidity instead of NOx  |
| **Env Summary**                 | <img src="images/display/env-summary.png" alt="Env Summary page" width="276">                               | CO₂, PM2.5, temperature and humidity                                    |
| **VOC Summary**                 | <img src="images/display/voc-summary.png" alt="VOC Summary page" width="276">                               | CO₂, PM2.5, VOC and NOx                                                 |
| **Large Numbers**               | <img src="images/display/large-numbers.png" alt="Large Numbers page" width="276">                           | CO₂, humidity, PM2.5 and temperature in the largest font, without units |
| **CO2 & PM2.5**                 | <img src="images/display/co2-and-pm25.png" alt="CO2 & PM2.5 page" width="276">                              | CO₂ and PM2.5 in large type                                             |
| **Temp & Humidity**             | <img src="images/display/temp-and-humidity.png" alt="Temp & Humidity page" width="276">                     | Temperature and humidity in large type                                  |
| **VOC & NOx**                   | <img src="images/display/voc-and-nox.png" alt="VOC & NOx page" width="276">                                 | VOC and NOx index in large type                                         |
| **Combo**                       | <img src="images/display/combo.png" alt="Combo page" width="276">                                           | Everything, with the US AQI for PM2.5                                   |
| **Off**                         | <img src="images/display/off.png" alt="Off page" width="276">                                               | Nothing: all pixels are off                                             |

_Example readings: CO₂ 1050 ppm, PM2.5 6.4 µg/m³, VOC 130, NOx 1, 21.4 °C, 48 %._

At startup a **boot page** shows the model, MAC address, firmware version and ESPHome
version for about 10 seconds.

★ default on first boot

The **AirGradient Default (Clock)** page uses Home Assistant time (via the native API),
so it needs the device adopted into Home Assistant — HA also supplies the timezone. The
clock shows `--:--` until the first time sync.

## Controls

- **Display Page** — dropdown selector in Home Assistant / web UI.
- **Display Contrast %** — slider (0–100) for screen brightness.
- **Display Temperature Unit** — °C or °F; applied to all pages that show temperature.
