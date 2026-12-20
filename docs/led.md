# LED indicator

The `led_combo` package drives a WS2812 11-LED strip (GPIO10). Eleven modes are
selectable from Home Assistant or the built-in web UI (default: **CO2 Bar**).

---

## Modes at a glance

| Mode                 | Looks like                                                                         | Shows                                                                                 |
| -------------------- | ---------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------- |
| **CO2 Bar ★**        | <img src="images/led/co2-bar.png" alt="CO2 Bar mode" width="276">                  | Fills from right to left: 1 LED below 600 ppm, all 11 from 1500 ppm                   |
| **PM2.5 Bar**        | <img src="images/led/pm25-bar.png" alt="PM2.5 Bar mode" width="276">               | Fills from right to left: 1 LED below 2.5 µg/m³, all 11 from 25 µg/m³                 |
| **GO IAQS**          | <img src="images/led/go-iaqs.png" alt="GO IAQS mode" width="276">                  | Fills from right to left as the GO IAQS score gets worse; the rightmost LED stays off |
| **5CO2+5PM2.5+1VOC** | <img src="images/led/5co2-5pm25-1voc.png" alt="5CO2+5PM2.5+1VOC mode" width="276"> | From left to right: 5 LEDs CO₂, 5 PM2.5, 1 VOC                                        |
| **5CO2+5PM2.5**      | <img src="images/led/5co2-5pm25.png" alt="5CO2+5PM2.5 mode" width="276">           | From left to right: 5 LEDs CO₂, 5 PM2.5, 1 off                                        |
| **5CO2+3PM25+1VOC**  | <img src="images/led/5co2-3pm25-1voc.png" alt="5CO2+3PM25+1VOC mode" width="276">  | From left to right: 5 LEDs CO₂, 3 PM2.5, 1 off, 1 VOC, 1 off                          |
| **CO2**              | <img src="images/led/co2.png" alt="CO2 mode" width="276">                          | All LEDs show CO₂                                                                     |
| **PM2.5**            | <img src="images/led/pm25.png" alt="PM2.5 mode" width="276">                       | All LEDs show PM2.5                                                                   |
| **VOC**              | <img src="images/led/voc.png" alt="VOC mode" width="276">                          | All LEDs show the VOC index                                                           |
| **Test**             | <img src="images/led/test.png" alt="Test mode" width="276">                        | All LEDs white at full brightness, to check the strip                                 |
| **Off**              | <img src="images/led/off.png" alt="Off mode" width="276">                          | All LEDs off                                                                          |

_Example readings: CO₂ 1050 ppm, PM2.5 6.4 µg/m³, VOC 130, NOx 1, 21.4 °C, 48 %._ _Drawn
at 100 % brightness; the default is 35 %, and colors on real LEDs look a little
different._

★ default on first boot

---

## How the bars fill

The CO₂ and PM2.5 bars grow and change color as the value rises. In the upper half of
each step the next LED already lights, dimmer than the rest (not when **LED Brightness
%** is below 30 %).

| CO₂      | CO2 Bar                                                                       |
| -------- | ----------------------------------------------------------------------------- |
| 500 ppm  | <img src="images/led/co2-bar-500.png" alt="CO2 Bar at 500 ppm" width="276">   |
| 800 ppm  | <img src="images/led/co2-bar-800.png" alt="CO2 Bar at 800 ppm" width="276">   |
| 1000 ppm | <img src="images/led/co2-bar-1000.png" alt="CO2 Bar at 1000 ppm" width="276"> |
| 1200 ppm | <img src="images/led/co2-bar-1200.png" alt="CO2 Bar at 1200 ppm" width="276"> |
| 1500 ppm | <img src="images/led/co2-bar-1500.png" alt="CO2 Bar at 1500 ppm" width="276"> |

| Bar mode      | 1 LED lit (right) | All 11 LEDs lit | Step per LED |
| ------------- | ----------------- | --------------- | ------------ |
| **CO2 Bar**   | < 600 ppm         | ≥ 1 500 ppm     | 100 ppm      |
| **PM2.5 Bar** | < 2.5 µg/m³       | ≥ 25 µg/m³      | 2.5 µg/m³    |

The GO IAQS bar shows the score from 10 (best, no LEDs) to 0 (worst, 10 LEDs):

| GO IAQS score | LEDs lit | Color  |
| ------------- | -------- | ------ |
| 8 – 10        | 0 – 2    | Green  |
| 4 – 7         | 3 – 6    | Orange |
| 0 – 3         | 7 – 10   | Red    |

---

## Color thresholds

Each color is reached at the value below, and the bar blends from one color to the next.
The color moves in small steps: 50 ppm for CO₂, 1.25 µg/m³ for PM2.5 and 25 for VOC.

| Color  | CO₂ (ppm) | PM2.5 (µg/m³) | VOC index |
| ------ | --------- | ------------- | --------- |
| Green  | 600       | 0             | 175       |
| Yellow | 900       | 5             | 225       |
| Orange | 1 000     | 10            | 300       |
| Red    | 1 200     | 15            | 375       |
| Purple | 1 500     | 25            | 475       |

Below the green value the bar is green, above the purple value it is purple.

CO₂ thresholds follow ASHRAE/UBA indoor ventilation guidance. For PM2.5, 5 and 15 µg/m³
are the yearly and daily limits of the 2021 WHO guidelines. VOC thresholds are
calibrated around the SGP41 baseline: 175 is typical clean indoor air; values above 200
indicate increasing VOC events.

All thresholds are configurable via `substitutions` in `packages/led_combo.yaml`.

---

## Brightness and effects

**Perceptual brightness correction** — ESPHome's default gamma correction (2.8) is
applied to the LEDs, so that the steps of the **LED Brightness %** slider look more
even.

**LED fade** — outer LEDs in each group are dimmed relative to the centre LED,
controlled by the **LED Fade %** slider. Set to 0 for uniform brightness across a group.

---

## Left LED notification override

A Home-Assistant-controllable overlay that lights the **leftmost LED** (index 0) on top
of whatever mode is active, for as long as it is switched on. Use it to surface a
notification from an HA automation (washing machine done, door open, alert, …) on the
air-quality bar, and switch it off again when the condition clears.

| Entity                                          | Type   | Purpose                                                                        |
| ----------------------------------------------- | ------ | ------------------------------------------------------------------------------ |
| **Left LED Notification**                       | switch | ON lights LED 0; OFF returns it to the current mode.                           |
| **Left LED Notification Color**                 | light  | Color-wheel picker for the overlay hue (default **white**).                    |
| **Left LED Notification Brightness %**          | number | Brightness of the overlay, **0–100 %** (default **100 %**).                    |
| **Left LED Notification Follow LED Brightness** | switch | Follow the bar's **LED Brightness %** instead of the slider (default **off**). |

Behaviour:

- Switching it **ON** lights LED 0 immediately in the chosen color; it stays lit until
  the switch is turned **OFF**, after which LED 0 shows whatever the current mode shows
  — e.g. CO₂ 4 000 ppm goes back to purple. It is a true overrule layered on top of
  every mode, not a new mode. There is no timer: switch it off from an automation (or
  add a `delay:` in the automation) when the notification should end.
- The switch state is restored after a reboot (default **off**), so a notification that
  is still active comes back after a power cut.
- Brightness is set by its own **Left LED Notification Brightness %** slider (default
  100 %), decoupled from the bar's **LED Brightness %** — so a notification can be full
  brightness even when the bar is dimmed. Turn on the **Left LED Notification Follow LED
  Brightness** switch to instead track the bar's **LED Brightness %**. The color light's
  own brightness slider is ignored; only its hue is used.
- The override survives the shared 5 s LED repaint because it is painted as the final
  step of the `update_leds` script.
- When **LED Mode** is **Off**, LED 0 stays dark even while the switch is on — a bar the
  user switched off stays dark. The notification appears as soon as a mode is selected
  again.
