# AirGradient ESPHome firmware

[![Validate configs](https://github.com/luukvisser/airgradient_esphome/actions/workflows/validate.yml/badge.svg)](https://github.com/luukvisser/airgradient_esphome/actions/workflows/validate.yml)
[![Build firmware](https://github.com/luukvisser/airgradient_esphome/actions/workflows/build-firmware.yml/badge.svg)](https://github.com/luukvisser/airgradient_esphome/actions/workflows/build-firmware.yml)
[![Pre-commit](https://github.com/luukvisser/airgradient_esphome/actions/workflows/pre-commit.yml/badge.svg)](https://github.com/luukvisser/airgradient_esphome/actions/workflows/pre-commit.yml)
[![Made for ESPHome](https://img.shields.io/badge/Made_for-ESPHome-blue?logo=esphome)](https://esphome.io/guides/made_for_esphome/)
[![License: GPL-3.0-only](https://img.shields.io/badge/License-GPL--3.0--only-green.svg)](LICENSE.txt)

ESPHome firmware for **AirGradient** air-quality monitors (ESP32-C3), built on top of
[MallocArray/airgradient_esphome](https://github.com/MallocArray/airgradient_esphome).
Designed to meet the [Made for ESPHome](https://esphome.io/guides/made_for_esphome/)
program requirements.

---

## Install firmware

Flash directly from the browser — no ESPHome or Python installation required:

**<https://luukvisser.github.io/airgradient_esphome/>**

The first install needs a USB-C data cable: AirGradient's own firmware cannot be
replaced over Wi-Fi. Later updates do go over Wi-Fi. Open the link in Chrome or Edge,
hold the BOOT button while you plug in the cable, and click **Connect**. The page lists
both devices; each has its own install button and update manifest:

| Device               | Update manifest                                                                       |
| -------------------- | ------------------------------------------------------------------------------------- |
| AirGradient ONE      | <https://luukvisser.github.io/airgradient_esphome/airgradient-one/manifest.json>      |
| AirGradient Open Air | <https://luukvisser.github.io/airgradient_esphome/airgradient-open-air/manifest.json> |

See [docs/firmware.md](docs/firmware.md) for all steps and OTA update details.

---

## Documentation

| Topic                      | File                                 |
| -------------------------- | ------------------------------------ |
| Installing firmware        | [docs/firmware.md](docs/firmware.md) |
| LED indicator — all modes  | [docs/led.md](docs/led.md)           |
| Display — all pages        | [docs/display.md](docs/display.md)   |
| Contributing & development | [CONTRIBUTING.md](CONTRIBUTING.md)   |
| Package reference          | [packages.md](packages.md)           |

---

## Supported devices

Every device is declared in [`devices.yaml`](devices.yaml):

- **AirGradient ONE** (`airgradient-one`) — ESP32-C3 indoor monitor (I-9PSL): PM2.5,
  CO₂, VOC/NOx, temperature/humidity, OLED display, RGB LED strip
  [![AirGradient ONE release](https://img.shields.io/github/v/release/luukvisser/airgradient_esphome?filter=airgradient-one%2F*&label=airgradient-one)](https://github.com/luukvisser/airgradient_esphome/releases?q=airgradient-one)
- **AirGradient Open Air** (`airgradient-open-air`) — ESP32-C3 outdoor monitor (O-1PST):
  PM2.5, CO₂, VOC/NOx, temperature/humidity (via PMS5003T)
  [![AirGradient Open Air release](https://img.shields.io/github/v/release/luukvisser/airgradient_esphome?filter=airgradient-open-air%2F*&label=airgradient-open-air)](https://github.com/luukvisser/airgradient_esphome/releases?q=airgradient-open-air)

---

## Notable changes from upstream

- **LED**: `led_co2` replaced by `led_combo` — eleven selectable modes, health-based
  thresholds, perceptual brightness correction, LED fade effect, plus a left-LED
  notification switch for Home Assistant automations (on until switched off; color and
  brightness configurable). See [docs/led.md](docs/led.md).
- **Display**: multi-page OLED with ten selectable pages plus a boot page, including an
  optional clock variant of the default page (Home Assistant time, with humidity moved
  into the NOx slot). See [docs/display.md](docs/display.md).
- **CI/CD**: full automated release pipeline — `validate.yml`, `build-firmware.yml`,
  `devices.yaml` registry, OTA via `update.http_request`. See
  [CONTRIBUTING.md](CONTRIBUTING.md).
- **Security & network**: encrypted API with a key set from Home Assistant, switches to
  turn off the web server, Bluetooth, OTA uploads and the fallback hotspot, an optional
  web password and verified HTTPS (see [Security & network](#security--network)); a
  Wi-Fi power-save select and a selectable update-check interval.
- **Scope**: D1 Mini / ESP8266 support removed; targets ESP32-C3 only.
- **Identity**: `name_add_mac_suffix: true`; project name `luukvisser.airgradient-one`.

---

## Feature comparison

An extensive comparison of every configurable feature, sensor, and toggle across the
three firmwares an AirGradient ONE / Open Air owner is likely to choose between. The
columns are pinned to specific released versions so it is clear what is being compared:

| Column                  | Project                                                                                                                                  | Version compared                                                                  |
| ----------------------- | ---------------------------------------------------------------------------------------------------------------------------------------- | --------------------------------------------------------------------------------- |
| **AirGradient (stock)** | [Open-Air-Foundation/firmware-one-openair](https://github.com/Open-Air-Foundation/firmware-one-openair) (formerly airgradienthq/arduino) | `3.6.x` (stable `3.6.2`; IAQS/SPS30 pre-releases 3.6.6); `3.7.x` not compared yet |
| **MallocArray**         | [MallocArray/airgradient_esphome](https://github.com/MallocArray/airgradient_esphome)                                                    | `5.3.7`                                                                           |
| **This repo**           | [luukvisser/airgradient_esphome](https://github.com/luukvisser/airgradient_esphome)                                                      | `airgradient-one/v2.0.1`, `airgradient-open-air/v2.0.1`                           |

**Legend for how a setting is changed:**

- ✅ **Runtime** — live control exposed in Home Assistant **and** the ESPHome web server
  (switch / select / number / button). No rebuild, no reflash.
- ⚙️ **Compile-time** — a YAML substitution only. Changing it means editing the config
  and reflashing/OTA.
- 📱 **App / cloud** — set in the AirGradient mobile app, stored on the AirGradient
  server, and pulled by the device on its periodic `GET /config` poll.
- 🔧 **Local REST** — settable on-device via the firmware's `PUT /config` HTTP endpoint
  (no cloud round-trip).
- ❌ — not available. ➖ — not applicable.

> The AirGradient (stock) column reflects settings the firmware reads from the
> AirGradient server config document (the JSON returned by
> `GET https://hw.airgradient.com/sensors/airgradient:<serial>/one/config`, mirrored by
> the local `GET/PUT /config` endpoint). Most stock settings are therefore both 📱 and
> 🔧. MallocArray runtime exposure varies by which optional package you include; cells
> reflect the default device configs shipped in that repo.

### At a glance: compile-time (MallocArray) → runtime (this repo)

The single biggest difference between MallocArray and this repo is **where** you change
a setting. MallocArray exposes many knobs only as YAML substitutions (⚙️) — changing one
means editing the config and **rebuilding + reflashing/OTA**. This repo promotes those
same knobs to live entities (✅) you can change from Home Assistant or the web server
**with no rebuild**. The settings that move from compile-time to runtime:

| Setting                            | MallocArray (compile-time ⚙️)                      | This repo (runtime ✅)                          |
| ---------------------------------- | -------------------------------------------------- | ----------------------------------------------- |
| LED indicator mode                 | ⚙️ fixed by which `led_*.yaml` package you include | ✅ **LED Mode** select — 11 modes, live         |
| CO₂ offset (ppm)                   | ⚙️ `co2_offset` substitution                       | ✅ **CO₂ Offset** number                        |
| CO₂ ABC interval (days)            | ⚙️/❌ fixed default (only on/off exposed)          | ✅ **ABC Interval** select (7/14/30/90/180)     |
| PM2.5 batch / SLR correction       | ⚙️ `pm_2_5_scaling_factor` / `pm_2_5_intercept`    | ✅ **Batch Preset** select                      |
| PM2.5 custom intercept / scaling   | ⚙️ substitutions                                   | ✅ **Intercept** + **Scaling Factor** numbers   |
| VOC learning-time offset           | ⚙️ `voc_learning_time_offset_hours`                | ✅ **VOC Learning Offset** select (days)        |
| NOx learning-time offset           | ⚙️ `nox_learning_time_offset_hours`                | ✅ **NOx Learning Offset** select (days)        |
| Temperature / humidity calibration | ⚙️/fixed (compensation baked in)                   | ✅ per-axis **scale + offset** numbers + resets |
| Display page                       | ⚙️ single- vs multi-page package (auto-rotates)    | ✅ **Display Page** dropdown (10 pages)         |

Everything below repeats these in context alongside the stock-firmware equivalents.

### Supported devices & build

| Device / build option                       | AirGradient (stock) | MallocArray                      | This repo |
| ------------------------------------------- | ------------------- | -------------------------------- | --------- |
| AirGradient ONE — I-9PSL (indoor, ESP32-C3) | ✅                  | ✅                               | ✅        |
| Open Air — O-1PST (outdoor, ESP32-C3)       | ✅                  | ✅                               | ✅        |
| Open Air — O-1PPT (dual PMS5003T)           | ✅                  | ✅ dual-PMS package              | ❌        |
| Open Air Max — O-M-1PPST (SPS30)            | ✅ (3.6.5+)         | ❌                               | ❌        |
| DIY Pro (indoor kit, D1 Mini / Lolin C3)    | ✅ legacy           | ✅ board package                 | ❌        |
| DIY Basic (ESP8266)                         | ✅ legacy           | ✅ `airgradient-basic`           | ❌        |
| Framework                                   | Arduino             | ESP-IDF (C3) / Arduino (ESP8266) | ESP-IDF   |
| CPU clock reduction (80 MHz)                | ❌                  | ⚙️ `cpu_clock_speed_80_mhz`      | ❌        |
| Hardware watchdog                           | ✅                  | ✅                               | ✅        |

### Connectivity & integrations

| Feature                                   | AirGradient (stock)          | MallocArray                             | This repo                               |
| ----------------------------------------- | ---------------------------- | --------------------------------------- | --------------------------------------- |
| AirGradient Dashboard upload              | 📱🔧 `postDataToAirGradient` | ✅ switch                               | ✅ switch                               |
| Home Assistant native API                 | ❌                           | ✅                                      | ✅                                      |
| ESPHome web server                        | ❌                           | ✅ (v2)                                 | ✅ (v3)                                 |
| Read all values over HTTP (REST)          | ✅ `/measures/current`       | ✅ web-server REST (`GET /sensor/<id>`) | ✅ web-server REST (`GET /sensor/<id>`) |
| Control entities over HTTP (REST)         | ✅ `PUT /config`             | ✅ web-server REST (`POST`)             | ✅ web-server REST (`POST`)             |
| AirGradient `/config` schema (read/write) | ✅ built-in                  | ❌ (ESPHome entities instead)           | ❌ (ESPHome entities instead)           |
| MQTT                                      | 📱🔧 `mqttBrokerUrl`         | ❌                                      | ❌                                      |
| Custom server / HTTP domain               | 📱🔧 `httpDomain`            | ❌                                      | ⚙️ URL pinned                           |
| Offline mode                              | 📱🔧 `offlineMode`           | ➖ local                                | ➖ local                                |
| Config source (`local`/`cloud`/`both`)    | 📱🔧 `configurationControl`  | ➖ local                                | ➖ local                                |
| Wi-Fi power save                          | ❌                           | ⚙️ `power_save_mode: LIGHT` (fixed)     | ✅ select: Off / Light / High, def Off  |

### Provisioning & updates

| Feature                                 | AirGradient (stock)         | MallocArray                   | This repo                                                     |
| --------------------------------------- | --------------------------- | ----------------------------- | ------------------------------------------------------------- |
| Wi-Fi AP fallback + captive portal      | ✅                          | ✅                            | ✅                                                            |
| Improv BLE provisioning                 | ❌                          | ❌                            | ✅ `improv_ble`                                               |
| Improv Serial provisioning              | ❌                          | ❌                            | ✅ `improv_serial`                                            |
| OTA firmware update                     | 📱 cloud OTA                | ✅ ESPHome                    | ✅ `http_request` manifest + ESPHome                          |
| Automatic new-firmware check            | ✅ polls AirGradient server | ❌ manual (ESPHome dashboard) | ✅ polls manifest; select Off / 6 h / 24 h / weekly, def 24 h |
| Dashboard adoption (`dashboard_import`) | ➖                          | ✅                            | ✅                                                            |
| Factory reset                           | 🔧 config / hold            | ✅ button                     | ✅ button                                                     |
| Safe-mode reboot                        | ❌                          | ✅ switch                     | ✅ button (`safe_mode`); also after 5 failed boots            |

### Security & network

- **Encrypted Home Assistant connection.** The native API uses Noise encryption. No key
  is baked into the shared firmware: Home Assistant sets a per-device key, after which
  only encrypted connections are accepted (a factory reset clears it). Until Home
  Assistant has set that key, any client could set it (and then upload firmware), so
  adopt new devices promptly. Details in [`security.yaml`](packages.md#securityyaml).
- **Switch off what you don't use.** Config switches in Home Assistant turn off the web
  server, Bluetooth, OTA uploads and the fallback hotspot, and set an optional web
  password; they can only be changed while Home Assistant is connected. Tip: once Home
  Assistant has set the API key, turn OTA Updates off (otherwise anyone on the network
  can upload firmware) and Bluetooth off. Details in
  [`switch_network_services.yaml`](packages.md#switch_network_servicesyaml).
- **Verified HTTPS.** Cloud uploads and firmware update checks only trust the roots in
  [`packages/certs/ca_bundle.pem`](packages/certs/ca_bundle.pem): AirGradient's own root
  CA (pinned, like AirGradient's firmware) and the public roots GitHub Pages uses, so a
  device on your network cannot impersonate either server with an ordinary certificate.
  One trust list serves both hosts, so AirGradient's CA is also trusted for the update
  host. A weekly CI check confirms both hosts still chain to the bundle.

### Sensors reported

| Feature                              | AirGradient (stock)    | MallocArray             | This repo                                  |
| ------------------------------------ | ---------------------- | ----------------------- | ------------------------------------------ |
| PM2.5 / PM10 / PM1.0                 | ✅                     | ✅                      | ✅                                         |
| PM2.5 reading precision              | rounded to whole µg/m³ | rounded to whole µg/m³  | ✅ 2 decimals (x.xx µg/m³)                 |
| PM0.3 particle count                 | ✅                     | ✅                      | ✅                                         |
| CO₂ (SenseAir S8)                    | ✅                     | ✅                      | ✅                                         |
| Temperature & humidity               | ✅                     | ✅                      | ✅                                         |
| Humidity reading precision           | rounded to whole %     | 1 decimal (x.x %)       | ✅ 2 decimals (ONE) · 1 decimal (Open Air) |
| VOC index / NOx index (SGP41)        | ✅                     | ✅                      | ✅                                         |
| PM2.5 AQI (US)                       | 📱 `pmStandard=us-aqi` | ⚙️ `sensor_nowcast_aqi` | ✅ PM2.5 AQI sensor                        |
| NowCast AQI                          | ❌                     | ⚙️ `sensor_nowcast_aqi` | ❌                                         |
| GO IAQS score (on-device)            | ✅ (3.6.6+)            | ❌                      | ✅ score + summary                         |
| Wi-Fi RSSI                           | ✅                     | ✅                      | ✅                                         |
| Uptime                               | ✅ boot count          | ✅                      | ✅                                         |
| Diagnostics (heap / CPU temp / loop) | limited                | ✅ `diagnostic_esp32`   | ✅ `diagnostic_esp32`                      |

### Calibration & correction

| Feature                                   | AirGradient (stock)                    | MallocArray                                                  | This repo                                                                                                                   |
| ----------------------------------------- | -------------------------------------- | ------------------------------------------------------------ | --------------------------------------------------------------------------------------------------------------------------- |
| PM measurement standard (µg/m³ vs US AQI) | 📱🔧 `pmStandard`                      | ➖                                                           | ➖                                                                                                                          |
| PM2.5 EPA 2021 correction                 | 📱🔧 `corrections.pm02=epa_2021`       | ✅ applied                                                   | ✅ applied, except with a Palas batch preset (see below)                                                                    |
| PM2.5 batch-specific (SLR) correction     | 📱🔧 `corrections.pm02=slr_*`          | ⚙️ `pm_2_5_scaling_factor` def 1 / `pm_2_5_intercept` def 0  | ✅ select: None / 12 PMS5003 presets (ONE) · None / 7 PMS5003T presets (Open Air); def None                                 |
| PM2.5 custom scaling factor               | 📱🔧 `corrections.pm02.slr`            | ⚙️ `pm_2_5_scaling_factor`, def 1 (= 1.0×)                   | ✅ number ×100: 0.001–200, def 100 (= 1.0×)                                                                                 |
| PM2.5 custom intercept                    | 📱🔧 `corrections.pm02.slr`            | ⚙️ `pm_2_5_intercept`, def 0                                 | ✅ number: −10 … 10, def 0                                                                                                  |
| PM update / publish interval              | ⚙️ (fixed)                             | ⚙️ `pm_update_interval` 30 s (2 min w/ extended-life pkg)    | ⚙️ `pm_update_interval` 30 s / `pm_publish_interval` 60 s                                                                   |
| CO₂ manual calibration (400 ppm)          | 📱🔧 `co2CalibrationRequested`         | ✅ button                                                    | ✅ button                                                                                                                   |
| CO₂ ABC enable / disable                  | 🔧 (via `abcDays`)                     | ✅ switch                                                    | ✅ switch (def on)                                                                                                          |
| CO₂ ABC interval                          | 📱🔧 `abcDays` (0–200, def 8)          | ❌ not exposed (SenseAir default)                            | ✅ select: 7 / 14 / 30 / 90 / 180 days, def 14                                                                              |
| CO₂ offset (ppm)                          | ❌                                     | ⚙️ `co2_offset`, def 0                                       | ✅ number: −400 … 400, def 27                                                                                               |
| CO₂ pressure compensation                 | ❌                                     | ❌                                                           | ✅ number 800–1100 hPa, def 1013.25 (no change); local pressure from HA scales the span above 400 ppm (+1.6 %/kPa, S8 spec) |
| Temp scale / offset                       | 📱🔧 `corrections.atmp`                | ⚙️ baked-in outdoor compensation (no range)                  | ✅ scale 0.5–2.0 def 1.0 · offset −10 … 10 °C def 0                                                                         |
| Humidity scale / offset                   | 📱🔧 `corrections.rhum`                | ⚙️ baked-in outdoor compensation (no range)                  | ✅ scale 0.5–2.0 def 1.0 · offset −20 … 20 % def 0                                                                          |
| Temp/humidity reset to defaults           | ➖                                     | ❌                                                           | ✅ reset buttons                                                                                                            |
| Show compensated vs raw on device         | 📱🔧 `monitorDisplayCompensatedValues` | ➖ (both published)                                          | ➖ (both published)                                                                                                         |
| VOC learning-time offset                  | 📱🔧 `tvocLearningOffset` (0–720 h)    | ⚙️ `voc_learning_time_offset_hours`, def 12 h (range 1–1000) | ✅ select: 0.5 / 1 / 7 / 14 / 30 days, def 1                                                                                |
| NOx learning-time offset                  | 📱🔧 `noxLearningOffset` (0–720 h)     | ⚙️ `nox_learning_time_offset_hours`, def 12 h (range 1–1000) | ✅ select: 0.5 / 1 / 7 / 14 / 30 days, def 1                                                                                |

#### PM2.5 batch calibration presets

AirGradient publishes SLR scaling factors for specific Plantower manufacturing batches
(the factor multiplies the PM0.3 particle count for readings up to 25 µg/m³). A
**Plantower** factor needs the EPA 2021 formula on top; a **Palas** factor already
matches a reference instrument, so the presets that use one skip the EPA formula. From
31 µg/m³ up the raw sensor value is used, with the EPA formula for a Plantower preset
and without it for a Palas preset, as in AirGradient's firmware. Between 25 and 31 the
result moves gradually from the one to the other. AirGradient's firmware switches at 31,
which makes PM2.5 jump when the two differ. Both limits apply to the value calculated
from the particle count.

In dry air the EPA formula adds more near zero than the sensor measured: at 50 %
humidity it makes 1.4 µg/m³ of a measured 0. Below 30 µg/m³ the result is therefore
never higher than the measured value, so PM2.5 runs down to 0 without a jump. At 50 %
humidity this makes a difference below 3 µg/m³, in drier air up to 12 µg/m³, and none
from 67 % up. This is the sensor's raw humidity, which on the Open Air is lower than the
humidity it shows: 34 % raw is shown as 50 %. AirGradient's firmware does this
differently: it reads 0 at a measured 0, and jumps to the full formula above it.

This repo bakes the factors into a runtime **Batch Preset** select — one per sensor,
since the two devices ship different Plantower modules:

- **AirGradient ONE** uses the **PMS5003** → _PMS5003 PM2.5 Batch Preset_
- **AirGradient Open Air** uses the **PMS5003T** (the variant that also reports
  temperature and humidity) → _PMS5003T PM2.5 Batch Preset_

Stock AirGradient applies these from the server `corrections.pm02` document; MallocArray
has no batch list — you enter the scaling factor by hand as a substitution. It always
applies the EPA formula, so a Palas factor entered there is corrected twice.

For two batches AirGradient lists a Palas factor as well, and prefers it: 0.014 for
`PMS5003_20250530` and 0.018 for `PMS5003T_20250208`. The presets here keep the
Plantower factor with the EPA formula.

**PMS5003 — AirGradient ONE** (12 presets)

| Batch (PMS5003)    | Scaling factor | Reference       | AirGradient (stock)             | MallocArray      | This repo |
| ------------------ | -------------- | --------------- | ------------------------------- | ---------------- | --------- |
| `PMS5003_20231030` | 0.02838        | Plantower + EPA | ✅ `slr_PMS5003_20231030`       | ⚙️ enter by hand | ✅ preset |
| `PMS5003_20231218` | 0.03525        | Plantower + EPA | ✅ `slr_PMS5003_20231218`       | ⚙️ enter by hand | ✅ preset |
| `PMS5003_20240104` | 0.02896        | Plantower + EPA | ✅ `slr_PMS5003_20240104`       | ⚙️ enter by hand | ✅ preset |
| `PMS5003_20240826` | 0.03863        | Plantower + EPA | ✅ dashboard SLR (undocumented) | ⚙️ enter by hand | ✅ preset |
| `PMS5003_20250116` | 0.02983        | Plantower + EPA | ✅ dashboard SLR (undocumented) | ⚙️ enter by hand | ✅ preset |
| `PMS5003_20250530` | 0.02411        | Plantower + EPA | ✅ dashboard SLR (undocumented) | ⚙️ enter by hand | ✅ preset |
| `PMS5003_20250720` | 0.004629       | Palas, no EPA   | ✅ dashboard SLR (undocumented) | ⚙️ enter by hand | ✅ preset |
| `PMS5003_20251218` | 0.016522       | Palas, no EPA   | ✅ dashboard SLR (undocumented) | ⚙️ enter by hand | ✅ preset |
| `PMS5003_20260225` | 0.004341       | Palas, no EPA   | ✅ dashboard SLR (undocumented) | ⚙️ enter by hand | ✅ preset |
| `PMS5003_20260410` | 0.005152       | Palas, no EPA   | ✅ dashboard SLR (undocumented) | ⚙️ enter by hand | ✅ preset |
| `PMS5003_20260108` | 0.014934       | Palas, no EPA   | not checked                     | ⚙️ enter by hand | ✅ preset |
| `PMS5003_20260617` | 0.00508        | Palas, no EPA   | not checked                     | ⚙️ enter by hand | ✅ preset |

**PMS5003T — AirGradient Open Air** (7 presets)

| Batch (PMS5003T)    | Scaling factor | Reference       | AirGradient (stock)             | MallocArray      | This repo |
| ------------------- | -------------- | --------------- | ------------------------------- | ---------------- | --------- |
| `PMS5003T_20240417` | 0.02799        | Plantower + EPA | ✅ dashboard SLR (undocumented) | ⚙️ enter by hand | ✅ preset |
| `PMS5003T_20240518` | 0.03394        | Plantower + EPA | ✅ dashboard SLR (undocumented) | ⚙️ enter by hand | ✅ preset |
| `PMS5003T_20240921` | 0.03343        | Plantower + EPA | ✅ dashboard SLR (undocumented) | ⚙️ enter by hand | ✅ preset |
| `PMS5003T_20241222` | 0.02080        | Plantower + EPA | ✅ dashboard SLR (undocumented) | ⚙️ enter by hand | ✅ preset |
| `PMS5003T_20250208` | 0.02719        | Plantower + EPA | ✅ dashboard SLR (undocumented) | ⚙️ enter by hand | ✅ preset |
| `PMS5003T_20260408` | 0.003964       | Palas, no EPA   | ✅ dashboard SLR (undocumented) | ⚙️ enter by hand | ✅ preset |
| `PMS5003T_20260923` | 0.00449        | Palas, no EPA   | not checked                     | ⚙️ enter by hand | ✅ preset |

> Stock AirGradient's `local-server.md` only documents the first three
> `slr_PMS5003_<date>` identifiers; the later batches — and the whole PMS5003T list —
> are applied as a dashboard/server scaling-factor correction. Whether the dashboard
> offers the three marked "not checked" is unknown; their factors are in AirGradient's
> table. This repo stores each factor ×100 internally (e.g. `2.838` → 0.02838), of which
> the web UI shows three decimals, and also allows a fully manual **Intercept** +
> **Scaling Factor**. Selecting **None (manual)** resets the factor to 1.0 and the
> intercept to 0, which disables batch correction and leaves the EPA 2021 curve on raw
> PM2.5. A factor or intercept typed by hand gets the EPA formula, also while a Palas
> preset is selected, unless it is that preset's own factor (also rounded to three
> decimals) with intercept 0. So type a Plantower factor, never a Palas one.

> **Batch list last updated: 2026-12-19.** These tables mirror
> [`packages/sensor_pms5003.yaml`](packages/sensor_pms5003.yaml) and
> [`packages/sensor_pms5003t.yaml`](packages/sensor_pms5003t.yaml), which are the source
> of truth. Check AirGradient's
> [PM batch correction factors](https://www.airgradient.com/documentation/kb/pm-batch-correction-factors)
> table for batches newer than the ones listed here, and update both the YAML and this
> section together.

### LED bar

| Feature                                  | AirGradient (stock)                              | MallocArray                                    | This repo                                                                                      |
| ---------------------------------------- | ------------------------------------------------ | ---------------------------------------------- | ---------------------------------------------------------------------------------------------- |
| LED bar on / off                         | 📱🔧 `ledBarMode=off`                            | ✅ toggle                                      | ✅ **Off** mode                                                                                |
| LED brightness                           | 📱🔧 `ledBarBrightness` (0–100)                  | ✅ slider 0–100 %, def 100                     | ✅ slider 0–100 %, def 35                                                                      |
| Perceptual (gamma) brightness correction | ❌                                               | ❌                                             | ✅                                                                                             |
| Edge-fade / bar softening                | ❌                                               | ✅ fade 0–100, def 20                          | ✅ **LED Fade %** 0–100, def 15                                                                |
| Mode selectable **at runtime**           | 📱🔧 `ledBarMode`                                | ❌ fixed by which `led_*` package              | ✅ **LED Mode** select (11), def CO₂ Bar                                                       |
| CO₂ mode                                 | 📱 `co2`                                         | ⚙️ `led_co2.yaml`                              | ✅                                                                                             |
| PM2.5 mode                               | 📱 `pm`                                          | ⚙️ `led_pm25.yaml`                             | ✅                                                                                             |
| VOC mode                                 | ❌                                               | ⚙️ `led_tvoc.yaml`                             | ✅                                                                                             |
| Combo (CO₂+PM2.5+VOC) modes              | ❌                                               | ⚙️ `led_combo.yaml` (one layout)               | ✅ several layouts                                                                             |
| Graduated single-metric bar (fill)       | ❌                                               | ❌                                             | ✅ CO₂ Bar / PM2.5 Bar                                                                         |
| Half-lit LED for sub-step resolution     | ❌                                               | ❌                                             | ✅ CO₂ Bar / PM2.5 Bar                                                                         |
| GO IAQS LED mode                         | 📱 `iaqs` (3.6.6+)                               | ❌                                             | ✅                                                                                             |
| LED test sequence                        | 📱🔧 `ledBarTestRequested`                       | ❌                                             | ✅ **Test** mode                                                                               |
| HA notification overlay (leftmost LED)   | ❌                                               | ❌                                             | ✅ **Left LED Notification** switch — on until switched off; color, brightness (or follow bar) |
| Color thresholds                         | ❌ fixed                                         | ⚙️ substitutions                               | ⚙️ substitutions                                                                               |
| LED refresh cadence                      | firmware loop — repainted each measurement cycle | repainted on every sensor publish (`on_value`) | fixed **5 s tick, synced with the display** + instant repaint on control change                |

#### LED bar scale & colours

The three firmwares treat the bar very differently:

- **AirGradient (stock)** — the bar **fills** LED-by-LED and snaps through five discrete
  colour bands.
- **MallocArray** — **all LEDs are always lit**; the whole bar shifts colour along a
  continuous gradient (there is no fill), with very loose default thresholds.
- **This repo** — the bar **fills** (with half-LED sub-steps in the Bar modes) along a
  continuous, tight health-based gradient.

**Value at which the bar is fully lit / reaches its top (purple) colour:**

| Metric | AirGradient (stock)                      | MallocArray                            | This repo                                    |
| ------ | ---------------------------------------- | -------------------------------------- | -------------------------------------------- |
| CO₂    | fills; fully lit in top band ≳ 2000 ppm  | always all lit — purple at ≥ 4000 ppm  | all 11 lit at **≥ 1500 ppm** (100 ppm/LED)   |
| PM2.5  | fills; fully lit in top band ≳ 125 µg/m³ | always all lit — purple at ≥ 201 µg/m³ | all 11 lit at **≥ 25 µg/m³** (2.5 µg/m³/LED) |

**CO₂ colour scale (ppm):**

| Colour      | AirGradient (stock) | MallocArray | This repo |
| ----------- | ------------------- | ----------- | --------- |
| 🟢 Green ≤  | 800                 | 400         | 600       |
| 🟡 Yellow ≤ | 1000                | 1000        | 900       |
| 🟠 Orange ≤ | 1500                | —           | 1000      |
| 🔴 Red ≤    | 2000                | 2000        | 1200      |
| 🟣 Purple ≥ | 2000                | 4000        | 1500      |

**PM2.5 colour scale (µg/m³):**

| Colour      | AirGradient (stock) | MallocArray | This repo |
| ----------- | ------------------- | ----------- | --------- |
| 🟢 Green ≤  | 9                   | 0           | 0         |
| 🟡 Yellow ≤ | 35                  | 11          | 5         |
| 🟠 Orange ≤ | 55                  | —           | 10        |
| 🔴 Red ≤    | 125                 | 56          | 15        |
| 🟣 Purple ≥ | 125                 | 201         | 25        |

> Net effect: MallocArray's defaults only turn the bar red/purple in genuinely extreme
> air (CO₂ 2000–4000 ppm), stock AirGradient reaches red around 1750–2000 ppm, while
> this repo hits purple by 1500 ppm — so on the same air this repo shows the most
> conservative (reddest) colour and MallocArray the most relaxed. AirGradient stock uses
> fixed bands; both ESPHome firmwares interpolate continuously, and this repo's
> thresholds are tunable via substitutions. Stock AirGradient figures are read from the
> firmware source and are approximate discrete bands.

### Display

| Feature                            | AirGradient (stock)                                 | MallocArray                                                        | This repo                                                                                                           |
| ---------------------------------- | --------------------------------------------------- | ------------------------------------------------------------------ | ------------------------------------------------------------------------------------------------------------------- |
| OLED display                       | ✅                                                  | ✅                                                                 | ✅                                                                                                                  |
| Brightness / contrast              | 📱🔧 `displayBrightness` (0–100)                    | ✅ contrast slider 0–100, def 100                                  | ✅ **Display Contrast %** 0–100, def 35                                                                             |
| Page selectable **at runtime**     | ❌ auto-cycle                                       | ⚙️ single vs multi-page pkg                                        | ✅ **Display Page** dropdown, def AirGradient Default                                                               |
| Number of pages                    | fixed set                                           | up to 7 (multi-page pkg)                                           | 10 pages + boot page                                                                                                |
| On-screen clock                    | ❌                                                  | ❌                                                                 | ✅ **AirGradient Default (Clock)** page — Home Assistant time top-right, humidity moves into the NOx slot           |
| Display refresh cadence            | firmware loop; auto-cycles screens (~5 s)           | ~1 s auto-refresh + **auto-rotates** pages every 5 s (`show_next`) | `update_interval: never` — redrawn on the shared **5 s tick**, selected page only (no rotation) + instant on change |
| Blank / off page (manual)          | 📱🔧 only `displayBrightness=0` (no blank page)     | ✅ selectable **blank** page                                       | ✅ dedicated **Off** page (fills screen black)                                                                      |
| Automatic display off (e.g. night) | 📱 cloud schedule — **online / server-driven only** | ✅ local — Home Assistant automation / ESPHome `time`              | ✅ local — Home Assistant automation / ESPHome `time`                                                               |
| Boot / splash page                 | ✅                                                  | limited                                                            | ✅ (name, MAC, firmware)                                                                                            |
| Temperature unit °C / °F           | 📱🔧 `temperatureUnit` + button                     | ✅ button + runtime                                                | ✅ select °C / °F (HA / web), def °C                                                                                |

> **Blank vs off, and auto-off.** Stock AirGradient has no dedicated blank/off page —
> the screen is only "hidden" by pushing `displayBrightness` to 0, and any _automatic_
> switch-off (e.g. dimming overnight) is scheduled in the cloud and therefore works
> **only while the monitor is online and talking to the AirGradient server**.
> MallocArray exposes a selectable blank page and this repo adds a dedicated **Off**
> page (it fills the panel black); in both ESPHome firmwares the display runs entirely
> **locally**, so auto-off is driven by a Home Assistant automation or an on-device
> ESPHome `time` schedule with no cloud dependency.

> **Clock page.** **AirGradient Default (Clock)** is a variant of the default page, not
> a separate layout: the top-right humidity readout becomes a clock and humidity takes
> over the NOx cell. Time comes from Home Assistant over the native API
> (`packages/time_homeassistant.yaml`), so HA also supplies the timezone — no on-device
> timezone setting. The clock reads `--:--` until the first sync and while HA is
> disconnected. ONE only; the Open Air has no display.

### Physical button

| Feature                             | AirGradient (stock) | MallocArray | This repo                     |
| ----------------------------------- | ------------------- | ----------- | ----------------------------- |
| Short press → toggle °C / °F        | ✅                  | ✅          | ❌ (unit via HA / web select) |
| Hold 1–5 s → CO₂ manual calibration | ✅                  | ✅          | ✅                            |
| Hold ~8 s → factory reset           | ✅                  | ✅          | ✅                            |
| Double-click → firmware update      | ❌                  | ❌          | ✅ check + install            |

> **Where the versions diverge in one line:** stock AirGradient centralises
> configuration in the app/cloud (with a local REST mirror) but exposes no Home
> Assistant/web-server controls; MallocArray moves configuration into ESPHome but leaves
> many knobs (LED mode, thresholds, CO₂ offset, learning offsets) as compile-time
> substitutions; this repo promotes those same knobs to **runtime** Home Assistant / web
> UI controls and adds an 11-mode LED selector, a 10-page display selector, and per-axis
> temperature/humidity calibration.

---

## Made for ESPHome compliance

| Requirement               | Where it's satisfied                               |
| ------------------------- | -------------------------------------------------- |
| ESP32 / supported variant | Set per device in its `packages/` board file       |
| `project` identification  | `esphome.project` in each device's YAML            |
| Open-source configuration | this repository                                    |
| User-applied updates      | `update.http_request` → per-device `manifest.json` |
| Wi-Fi provisioning (BLE)  | `improv_ble`                                       |
| Wi-Fi provisioning (USB)  | `improv_serial`                                    |
| Fallback Wi-Fi AP         | `wifi.ap` + `captive_portal`                       |
| Dashboard adoption        | `dashboard_import.package_import_url`              |
| No secrets / static IPs   | credential fields are commented out                |
| IDs on components         | every top-level component has an explicit `id:`    |

---

## License

This project is licensed under the **GNU General Public License v3.0 only** (SPDX:
`GPL-3.0-only`). The full text is in [LICENSE.txt](LICENSE.txt).

```text
Copyright (C) 2021-2025 Joshua Post and the MallocArray/airgradient_esphome contributors
Copyright (C) 2026 Luuk Visser
```

### Modified fork

This repository is a **modified fork** of
[MallocArray/airgradient_esphome](https://github.com/MallocArray/airgradient_esphome),
which is itself GPL-3.0. It retains the full upstream commit history; modifications by
this fork's author date from April 2026 onwards. See
[Notable changes from upstream](#notable-changes-from-upstream) for what differs.

Upstream is distributed under GPL-3.0 **without** an "or any later version" clause, so
this fork is `GPL-3.0-only` as well — the later-version option cannot be added
unilaterally to a derivative work.

### Firmware binaries

The `.bin` files published through
[GitHub Releases](https://github.com/luukvisser/airgradient_esphome/releases) and the
[web installer](https://luukvisser.github.io/airgradient_esphome/) are built by
[`build-firmware.yml`](.github/workflows/build-firmware.yml) from this repository. The
corresponding source for any released binary is the `<slug>/v<version>` tag it was built
from.

### Third-party

ESPHome is dual-licensed — MIT for the Python codebase, GPL-3.0 for the C++/runtime code
(`.c`, `.cpp`, `.h`, `.hpp`, `.tcc`, `.ino`). Both are compatible with this project's
GPL-3.0 licensing.
