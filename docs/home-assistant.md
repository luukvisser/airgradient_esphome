# In Home Assistant

This is how an AirGradient ONE with this firmware looks on its device page in Home
Assistant (**Settings → Devices & services → ESPHome**). You never need to rebuild the
firmware for a setting on this page. Most changes work at once. Sensor corrections show
at the next reading, and the two **SGP41 Learning Time Offset** settings wait for the
next restart.

The pictures show a simulated monitor with example readings and the default settings
(only the color window shows another color). A real one has the last part of its MAC
address behind the name. An Open Air has no display and LED bar, so it does not have
their settings, and some of its other settings have a different name. The Open Air with
two particle sensors (O-1PPT) has no CO₂ sensor either, and shows each particle sensor
separately as well as their average
([how](pm25.md#two-particle-sensors-open-air-o-1ppt)).

## Sensors

<img src="images/home-assistant/sensors.png" alt="List of 12 sensors, from Carbon Dioxide to VOC index" width="440">

## Settings

All settings, with no menu open:

<img src="images/home-assistant/configuration.png" alt="The Configuration list with all settings of the AirGradient ONE" width="440">

The two menus with the most choices:

<img src="images/home-assistant/menu-led-mode.png" alt="The LED Mode menu with its eleven modes" width="400">
<img src="images/home-assistant/menu-display-page.png" alt="The Display Page menu with its ten pages" width="400">

What the modes and pages look like: [LED bar](led.md) and [display](display.md).

The left LED can show your own notifications in
[any color](led.md#left-led-notification-override):

<img src="images/home-assistant/color.png" alt="Color wheel for the Left LED Notification Color" width="400">

The [package reference](../packages.md) explains each setting, and
[PM2.5 correction](pm25.md) helps you choose the **PMS5003 PM2.5 Batch Preset**.

## Diagnostic

<img src="images/home-assistant/diagnostic.png" alt="The Diagnostic list, with the firmware update and the restart buttons" width="440">

Seven more entities are off by default, such as the raw sensor values and the factory
reset. Click **+7 disabled entities** to see them, then open one to switch it on.

---

_Want to make these pictures yourself? See
[scripts/ha_screenshots](../scripts/ha_screenshots/README.md)._
