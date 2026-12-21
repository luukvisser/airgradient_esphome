# AirGradient ESPHome firmware

**Local firmware for the AirGradient ONE and Open Air, made for Home Assistant. Install
it from your browser and change the settings live, without rebuilding.**

[![Validate configs](https://github.com/luukvisser/airgradient_esphome/actions/workflows/validate.yml/badge.svg)](https://github.com/luukvisser/airgradient_esphome/actions/workflows/validate.yml)
[![Host tests](https://github.com/luukvisser/airgradient_esphome/actions/workflows/host-tests.yml/badge.svg)](https://github.com/luukvisser/airgradient_esphome/actions/workflows/host-tests.yml)
[![Build firmware](https://github.com/luukvisser/airgradient_esphome/actions/workflows/build-firmware.yml/badge.svg)](https://github.com/luukvisser/airgradient_esphome/actions/workflows/build-firmware.yml)
[![AirGradient ONE release](https://img.shields.io/github/v/release/luukvisser/airgradient_esphome?filter=airgradient-one%2F*&label=airgradient-one)](https://github.com/luukvisser/airgradient_esphome/releases?q=airgradient-one)
[![AirGradient Open Air release](https://img.shields.io/github/v/release/luukvisser/airgradient_esphome?filter=airgradient-open-air%2F*&label=airgradient-open-air)](https://github.com/luukvisser/airgradient_esphome/releases?q=airgradient-open-air)
[![AirGradient Open Air (dual PM) release](https://img.shields.io/github/v/release/luukvisser/airgradient_esphome?filter=airgradient-open-air-o-1ppt%2F*&label=airgradient-open-air-o-1ppt)](https://github.com/luukvisser/airgradient_esphome/releases?q=airgradient-open-air-o-1ppt)
[![Built with ESPHome](https://img.shields.io/badge/Built_with-ESPHome-blue?logo=esphome)](https://esphome.io)
[![License: GPL-3.0-only](https://img.shields.io/badge/License-GPL--3.0--only-green.svg)](LICENSE.txt)

**[Install from your browser](https://luukvisser.github.io/airgradient_esphome/)** ·
[What is different](#what-is-different) · [Full comparison](docs/comparison.md) ·
[Documentation](#documentation) ·
[Releases](https://github.com/luukvisser/airgradient_esphome/releases)

This is a fork of
[MallocArray/airgradient_esphome](https://github.com/MallocArray/airgradient_esphome),
the project it is built on. It is not made or supported by AirGradient.

![An AirGradient ONE with its display and LED bar lit](docs/images/airgradient-one.jpg)

| AirGradient Default                                                                                         | AirGradient Default (Clock)                                                                                         | Large Numbers                                                             |
| ----------------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------------- |
| ![Display with temperature, humidity, CO₂, PM2.5, VOC and NOx](docs/images/display/airgradient-default.png) | ![Display with temperature, clock, CO₂, PM2.5, VOC and humidity](docs/images/display/airgradient-default-clock.png) | ![Display with only large numbers](docs/images/display/large-numbers.png) |

| CO2 Bar                                                                                 | 5CO2+5PM2.5+1VOC                                                                   | GO IAQS                                          |
| --------------------------------------------------------------------------------------- | ---------------------------------------------------------------------------------- | ------------------------------------------------ |
| ![Six orange LEDs on the right and a dim one next to them](docs/images/led/co2-bar.png) | ![Five orange, five yellow and one green LED](docs/images/led/5co2-5pm25-1voc.png) | ![Four orange LEDs](docs/images/led/go-iaqs.png) |

Three of the ten [display pages](docs/display.md) and three of the eleven
[LED modes](docs/led.md) of the AirGradient ONE, drawn by the firmware's own code with
example readings. The LEDs are shown at full brightness; the default is 35 %.

## How I use them at home

Six monitors at home: five ONEs indoors (living room, bedrooms, attic) and one Open Air
in the garden. Home Assistant reads them locally; nothing leaves the house unless I
switch a cloud upload on.

Most earn their place in automations, not on a dashboard:

- **CO₂ warnings.** CO₂ in a kids' bedroom above 1000 ppm for five minutes pushes our
  phones: the ventilation is on, but not coping.
- **A notice light.** The living-room monitor's left LED lights up when the washing
  machine is done; off when the next load starts, on "seen", or after two hours.
- **Screens that follow the house.** Display and LEDs follow the house state: on by day,
  dimmed in the evening, off at night or when away — except the living room in the
  evening, so a dark window does not show that nobody is home.
- **Ventilation.** Follows the monitors: up with CO₂ and temperature, and closed when
  the outdoor Open Air measures smog (wildfire, barbecue), so polluted air stays
  outside.
- **Pressure compensation.** Measured air pressure is pushed to each CO₂ sensor every
  few minutes; without it, the sensor assumes a fixed pressure.
- **Moisture, compared fairly.** Temperature and humidity become a mixing ratio (grams
  of water per kg of dry air), so rooms and garden compare directly; ventilation only
  brings in outside air when it is drier.

Two footnotes on the hardware. Two ONEs had a broken right-most LED; AirGradient
replaced both quickly and without fuss — a shout-out to their service and products. One
of their own updates broke the Wi-Fi connection.

## What is different

There are three common choices of firmware for these monitors:

|                     | This firmware                                        | MallocArray                                     | AirGradient's own                                                                                     |
| ------------------- | ---------------------------------------------------- | ----------------------------------------------- | ----------------------------------------------------------------------------------------------------- |
| **Change settings** | Live, in Home Assistant or on the monitor's web page | Some live, others in YAML followed by a rebuild | AirGradient dashboard, local API or Home Assistant                                                    |
| **Settings (ONE)**  | 34 live, folded into 9 dropdowns                     | 18 live as flat switches, rest in YAML          | ~20, via the app or local API                                                                         |
| **Install**         | One button in the browser, over USB                  | With ESPHome, or a `.bin` file over USB         | Already on the monitor                                                                                |
| **Updates**         | Checks by itself, you decide when to install         | Build and install with ESPHome                  | Automatic, from AirGradient                                                                           |
| **Home Assistant**  | ESPHome: the monitor sends each new value            | ESPHome: the monitor sends each new value       | [AirGradient integration](https://www.home-assistant.io/integrations/airgradient/): asks every minute |
| **LED bar (ONE)**   | 11 modes, chosen live                                | 4 layouts, chosen in YAML                       | CO₂, PM2.5, GO IAQS or off                                                                            |
| **Display (ONE)**   | 10 pages, one of them with a clock; pick one         | Rotates through the pages you switch on         | One screen                                                                                            |
| **Monitors**        | ONE and Open Air, with one or two particle sensors   | Also DIY Basic and Pro                          | All AirGradient monitors, some with their own version                                                 |

All three can work without the AirGradient cloud, and all three can send your readings
to the AirGradient dashboard.

The AirGradient app still works with this firmware: with **Upload to AirGradient
Dashboard** switched on, it shows your readings. You cannot edit the monitor's settings
from within the app — those are changed in Home Assistant or on the monitor's web page.

**Another firmware may suit you better:**

- **AirGradient's own**, if you want to change settings from the AirGradient app, want
  MQTT without editing YAML, want AirGradient's support, or have an Open Air Max.
- **MallocArray's**, if you have a DIY Basic or a Pro, want the NowCast AQI, or like to
  put together your own package selection.

The [full comparison](docs/comparison.md) goes through every setting and sensor.

## Features

- **Calibrate without rebuilding:** CO₂ offset and baseline period, scale and offset for
  temperature and humidity, and AirGradient's correction for
  [your batch of PM2.5 sensor](docs/pm25.md).
- **Smooth PM2.5:** two decimals in Home Assistant, runs down to 0 without a jump, and
  has no step where the correction formula changes.
- **Air pressure correction for CO₂:** Home Assistant can send the local air pressure to
  the monitor.
- **LED bar with 11 modes:** a bar for CO₂ or PM2.5, all sensors side by side, or the GO
  IAQS score. [All LED modes](docs/led.md)
- **LED for your own notifications:** an automation can light the left LED in any color.
- **Display with 10 pages:** including a clock and an off page.
  [All display pages](docs/display.md)
- **Switch off what you do not use:** the web server, Bluetooth, over-the-air uploads
  and the fallback hotspot each have a switch.
- **Encrypted connection:** Home Assistant sets a separate key for each monitor, and
  cloud uploads and update checks only accept verified servers.

### Settings in Home Assistant

| Sensors                                                                                         | All settings                                                                                                     | Diagnostic                                                                                                          |
| ----------------------------------------------------------------------------------------------- | ---------------------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------- |
| ![List of 12 sensors, from Carbon Dioxide to VOC index](docs/images/home-assistant/sensors.png) | ![The Configuration list with all settings of the AirGradient ONE](docs/images/home-assistant/configuration.png) | ![The Diagnostic list, with the firmware update and the restart buttons](docs/images/home-assistant/diagnostic.png) |

A simulated AirGradient ONE. [All sensors and settings](docs/home-assistant.md)

## Supported monitors

| Monitor                  | Model  | Measures                                                                                   | Display and LED bar |
| ------------------------ | ------ | ------------------------------------------------------------------------------------------ | ------------------- |
| **AirGradient ONE**      | I-9PSL | PM1, PM2.5, PM10, CO₂, VOC, NOx, temperature, humidity                                     | Yes                 |
| **AirGradient Open Air** | O-1PST | PM1, PM2.5, PM10, CO₂, VOC, NOx, temperature, humidity                                     | No                  |
| **AirGradient Open Air** | O-1PPT | PM1, PM2.5, PM10, VOC, NOx, temperature, humidity (two particle sensors, averaged; no CO₂) | No                  |

All three have an ESP32-C3 chip. The model number is on the label of the monitor.

The O-1PPT firmware has not run on a real monitor yet. Reports are welcome.

## Install

You need a USB-C **data** cable and Chrome or Edge on a computer. Only the first install
needs the cable; later updates go over Wi-Fi.

1. Open the **[installer](https://luukvisser.github.io/airgradient_esphome/)**.
2. Hold the BOOT button (through the pin hole) while you plug in the cable.
3. Click **Connect** next to your monitor and follow the steps. Let it erase the monitor
   if it still has other firmware.
4. Enter your Wi-Fi details, then add the monitor in Home Assistant.

[Installing firmware](docs/firmware.md) has more detail, help when the monitor is not
found, and [how to secure it](docs/firmware.md#secure-your-monitor) after the first
install.

## Documentation

| I want to…                                     | Read                                        |
| ---------------------------------------------- | ------------------------------------------- |
| Install, update or secure a monitor            | [Installing firmware](docs/firmware.md)     |
| See all sensors and settings                   | [In Home Assistant](docs/home-assistant.md) |
| Choose an LED mode or use the notification LED | [LED bar](docs/led.md)                      |
| Choose a display page                          | [Display](docs/display.md)                  |
| Pick the right PM2.5 correction                | [PM2.5 correction](docs/pm25.md)            |
| Calibrate CO₂, or look up a setting            | [Package reference](packages.md)            |
| Compare the three firmwares in detail          | [Full comparison](docs/comparison.md)       |
| Change the code or add a monitor               | [Contributing](CONTRIBUTING.md)             |

## FAQ

**Does the AirGradient app still work?** Yes, for readings: switch on **Upload to
AirGradient Dashboard** (the monitor's serial must be registered in your AirGradient
account) and the app shows them. Settings cannot be edited from the app — they live in
Home Assistant or on the monitor's web page.

**Can I go back to AirGradient's own firmware?** Yes. Flash it over USB following
AirGradient's own instructions and let the installer erase the device. Settings do not
carry over between firmwares; reinstalling _this_ firmware can keep them (skip the
erase) — see [Installing firmware](docs/firmware.md).

**Does it need internet or the AirGradient cloud?** No. Home Assistant reaches the
monitor locally, cloud upload has its own switch, and **Update Check Interval** can be
set to Off.

**Do updates keep my settings?** Yes. Settings are stored on the monitor and restored
after a restart or update; only a fresh, erased install starts from the defaults.

**Which monitors are supported?** The ONE (I-9PSL) and the Open Air, with one particle
sensor and CO₂ (O-1PST) or with two particle sensors (O-1PPT). For an Open Air Max or
DIY boards, another firmware fits better — see [What is different](#what-is-different).

## Build it yourself

You do not need this for normal use. With ESPHome 2026.10.0 or newer:

```bash
git clone https://github.com/luukvisser/airgradient_esphome.git
cd airgradient_esphome
esphome run airgradient-one.yaml   # or airgradient-open-air.yaml or airgradient-open-air-o-1ppt.yaml
```

Each feature is a separate file in [`packages/`](packages/), so you can leave parts out
or change their defaults. The [package reference](packages.md) describes them all.

## Contributing

Bug reports and pull requests are welcome. [CONTRIBUTING.md](CONTRIBUTING.md) explains
the setup, the conventions and how a release is made.

## Credits and license

This repository is a **modified fork** of
[MallocArray/airgradient_esphome](https://github.com/MallocArray/airgradient_esphome) by
Joshua Post and contributors, and keeps its full commit history. The changes in this
fork date from April 2026 onwards; the [comparison](docs/comparison.md) shows what
differs.

```text
Copyright (C) 2021-2025 Joshua Post and the MallocArray/airgradient_esphome contributors
Copyright (C) 2026 Luuk Visser
```

Licensed under the **GNU General Public License v3.0 only** (`GPL-3.0-only`), see
[LICENSE.txt](LICENSE.txt). Upstream has no "or any later version" clause, so this fork
cannot add one.

The `.bin` files in the
[releases](https://github.com/luukvisser/airgradient_esphome/releases) and the
[installer](https://luukvisser.github.io/airgradient_esphome/) are built from this
repository by [`build-firmware.yml`](.github/workflows/build-firmware.yml); the source
of each one is the `<slug>/v<version>` tag it was built from. ESPHome itself is licensed
under MIT (Python) and GPL-3.0 (C++).
