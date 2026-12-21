# Feature comparison

The settings and sensors of the three firmwares an AirGradient ONE or Open Air owner is
likely to choose between. The short version is in the
[README](../README.md#what-is-different). The columns are pinned to fixed versions, so
it is clear what is compared:

| Column                  | Project                                                                                                                                  | Version compared                                                                              |
| ----------------------- | ---------------------------------------------------------------------------------------------------------------------------------------- | --------------------------------------------------------------------------------------------- |
| **AirGradient (stock)** | [Open-Air-Foundation/firmware-one-openair](https://github.com/Open-Air-Foundation/firmware-one-openair) (formerly airgradienthq/arduino) | `3.7.0` source (commit d89e4c8)                                                               |
| **MallocArray**         | [MallocArray/airgradient_esphome](https://github.com/MallocArray/airgradient_esphome)                                                    | `5.3.8`                                                                                       |
| **This repo**           | [luukvisser/airgradient_esphome](https://github.com/luukvisser/airgradient_esphome)                                                      | `airgradient-one/v2.1.2`, `airgradient-open-air/v2.1.2`, `airgradient-open-air-o-1ppt/v1.0.0` |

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
> 🔧. Home Assistant's
> [AirGradient integration](https://www.home-assistant.io/integrations/airgradient/)
> uses that local endpoint and offers part of them as entities, once its Configuration
> source is set to Local. MallocArray runtime exposure varies by which optional package
> you include; cells reflect the default device configs shipped in that repo.

## At a glance: from a rebuild to a live setting

The biggest difference between MallocArray and this repo is **where** you change a
setting. These settings need a YAML change and a rebuild there (⚙️) or cannot be set
(❌), and can be changed live in Home Assistant or on the web page here (✅):

| Setting                            | MallocArray (compile-time ⚙️)                      | This repo (runtime ✅)                              |
| ---------------------------------- | -------------------------------------------------- | --------------------------------------------------- |
| LED indicator mode                 | ⚙️ fixed by which `led_*.yaml` package you include | ✅ **LED Mode** select — 11 modes, live             |
| CO₂ offset (ppm)                   | ⚙️ `co2_offset` substitution                       | ✅ **CO₂ Offset** number                            |
| CO₂ ABC interval (days)            | ❌ only on/off                                     | ✅ **ABC Interval** select (7/14/30/90/180)         |
| PM2.5 batch / SLR correction       | ⚙️ `pm_2_5_scaling_factor` / `pm_2_5_intercept`    | ✅ **Batch Preset** select                          |
| PM2.5 custom intercept / scaling   | ⚙️ substitutions                                   | ✅ **Intercept** + **Scaling Factor** numbers       |
| VOC learning-time offset           | ⚙️ `voc_learning_time_offset_hours`                | ✅ **VOC Learning Offset** select (after a restart) |
| NOx learning-time offset           | ⚙️ `nox_learning_time_offset_hours`                | ✅ **NOx Learning Offset** select (after a restart) |
| Temperature / humidity calibration | ❌ fixed compensation (Open Air), none (ONE)       | ✅ per-axis **scale + offset** numbers + resets     |

The tables below repeat these next to the stock firmware.

## Supported devices & build

| Device / build option                       | AirGradient (stock)                                                                                        | MallocArray                      | This repo |
| ------------------------------------------- | ---------------------------------------------------------------------------------------------------------- | -------------------------------- | --------- |
| AirGradient ONE — I-9PSL (indoor, ESP32-C3) | ✅                                                                                                         | ✅                               | ✅        |
| Open Air — O-1PST (outdoor, ESP32-C3)       | ✅                                                                                                         | ✅                               | ✅        |
| Open Air — O-1PPT (dual PMS5003T)           | ✅                                                                                                         | ✅ dual-PMS package              | ✅        |
| Open Air Max — O-M-1PPST (SPS30)            | ✅ separate firmware ([firmware-openair-max](https://github.com/Open-Air-Foundation/firmware-openair-max)) | ❌                               | ❌        |
| DIY Pro (indoor kit, D1 Mini / Lolin C3)    | ✅ legacy                                                                                                  | ✅ board package                 | ❌        |
| DIY Basic (ESP8266)                         | ✅ legacy                                                                                                  | ✅ `airgradient-basic`           | ❌        |
| Framework                                   | Arduino                                                                                                    | ESP-IDF (C3) / Arduino (ESP8266) | ESP-IDF   |
| CPU clock reduction (80 MHz)                | ❌                                                                                                         | ⚙️ `cpu_clock_speed_80_mhz`      | ❌        |
| Hardware watchdog                           | ✅                                                                                                         | ✅                               | ✅        |

## Connectivity & integrations

| Feature                                   | AirGradient (stock)                                | MallocArray                         | This repo                               |
| ----------------------------------------- | -------------------------------------------------- | ----------------------------------- | --------------------------------------- |
| AirGradient Dashboard upload              | 📱🔧 `postDataToAirGradient`                       | ✅ switch                           | ✅ switch                               |
| Dashboard upload interval (Wi-Fi)         | 1 min                                              | 2.5 min                             | 1 min                                   |
| Home Assistant native API                 | ❌ own integration, asks every minute              | ✅                                  | ✅                                      |
| ESPHome web server                        | ❌                                                 | ⚙️ add `web_server:`                | ✅ (v3)                                 |
| Read all values over HTTP (REST)          | ✅ `/measures/current`                             | ⚙️ with `web_server:`               | ✅ web-server REST (`GET /sensor/<id>`) |
| Control entities over HTTP (REST)         | ✅ `PUT /config`                                   | ⚙️ with `web_server:`               | ✅ web-server REST (`POST`)             |
| AirGradient `/config` schema (read/write) | ✅ built-in                                        | ❌ (ESPHome entities instead)       | ❌ (ESPHome entities instead)           |
| MQTT                                      | 📱🔧 `mqttBrokerUrl`                               | ⚙️ add `mqtt:`                      | ⚙️ add `mqtt:`                          |
| Prometheus / OpenMetrics                  | ✅ `/metrics`                                      | ⚙️ add `prometheus:`                | ⚙️ add `prometheus:`                    |
| Custom server / HTTP domain               | 📱🔧 `httpDomain`                                  | ❌                                  | ❌                                      |
| Offline mode                              | button at startup (ONE only)                       | ➖ local                            | ➖ local                                |
| Cloud connection off                      | on the Wi-Fi setup page (`disableCloudConnection`) | ✅ dashboard upload switch          | ✅ dashboard upload switch              |
| Config source (`local`/`cloud`/`both`)    | 📱🔧 `configurationControl`                        | ➖ local                            | ➖ local                                |
| Wi-Fi power save                          | ❌                                                 | ⚙️ not set (ESPHome default: Light) | ✅ select: Off / Light / High, def Off  |

## Provisioning & updates

| Feature                                 | AirGradient (stock)                        | MallocArray                       | This repo                                                         |
| --------------------------------------- | ------------------------------------------ | --------------------------------- | ----------------------------------------------------------------- |
| Wi-Fi AP fallback + captive portal      | ✅                                         | ✅                                | ✅                                                                |
| Improv BLE provisioning                 | ❌ own Bluetooth setup (3.6.0+)            | ❌                                | ✅ `improv_ble`                                                   |
| Improv Serial provisioning              | ❌                                         | ❌                                | ✅ `improv_serial`                                                |
| OTA firmware update                     | 📱 cloud OTA                               | ✅ ESPHome                        | ✅ `http_request` manifest + ESPHome                              |
| Automatic new-firmware check            | ✅ polls AirGradient server                | ❌ manual (ESPHome dashboard)     | ✅ polls manifest; select Off / 6 h / 24 h / weekly, def 24 h     |
| Dashboard adoption (`dashboard_import`) | ➖                                         | ✅                                | ✅                                                                |
| Factory reset                           | button hold, or a USB serial command (3.7) | ⚙️ `button_factory_reset` package | ✅ button                                                         |
| Safe-mode reboot                        | ❌                                         | ⚙️ `switch_safe_mode` package     | ✅ button (`safe_mode`); also after 5 failed boots                |
| Server certificate checked (HTTPS)      | ✅ AirGradient only                        | ❌ `verify_ssl: false`            | ✅ AirGradient and the update server                              |
| Home Assistant encryption               | ➖                                         | ⚙️ add a key                      | ✅ key set by Home Assistant                                      |
| Turn network services off               | ❌                                         | ❌                                | ✅ switches: web server, Bluetooth, OTA uploads, fallback hotspot |

## Sensors reported

| Feature                              | AirGradient (stock)                                                                      | MallocArray                             | This repo                                                                                     |
| ------------------------------------ | ---------------------------------------------------------------------------------------- | --------------------------------------- | --------------------------------------------------------------------------------------------- |
| PM2.5 / PM10 / PM1.0                 | ✅                                                                                       | ✅                                      | ✅                                                                                            |
| PM2.5 reading precision              | 2 decimals in the local API, whole numbers on the display                                | rounded to whole µg/m³                  | 2 decimals in Home Assistant and on the web page, 0 or 1 on the display                       |
| PM0.3 particle count                 | ✅                                                                                       | ✅                                      | ✅                                                                                            |
| CO₂ (SenseAir S8)                    | ✅                                                                                       | ✅                                      | ✅                                                                                            |
| Temperature & humidity               | ✅                                                                                       | ✅                                      | ✅                                                                                            |
| Humidity reading precision           | 2 decimals in the local API, whole numbers on the display                                | 2 decimals (ONE) · 1 decimal (Open Air) | 2 decimals (ONE) or 1 (Open Air) in Home Assistant and on the web page, 0 or 1 on the display |
| VOC index / NOx index (SGP41)        | ✅                                                                                       | ✅                                      | ✅                                                                                            |
| PM2.5 AQI (US)                       | 📱🔧 `pmStandard=us-aqi`                                                                 | ✅ AQI sensor (PM2.5 and PM10)          | ✅ PM2.5 AQI sensor                                                                           |
| NowCast AQI                          | ❌                                                                                       | ⚙️ `sensor_nowcast_aqi`                 | ❌                                                                                            |
| GO IAQS score (on-device)            | ✅ (3.6.6+)                                                                              | ❌                                      | ✅ score + summary                                                                            |
| Wi-Fi RSSI                           | ✅                                                                                       | ✅                                      | ✅                                                                                            |
| Uptime                               | ❌ (`boot` counts measurement cycles)                                                    | ✅                                      | ✅                                                                                            |
| Diagnostics (heap / CPU temp / loop) | free memory and reset reason, in the upload to AirGradient's cloud, not in the local API | ⚙️ `diagnostic_esp32` package           | ✅ `diagnostic_esp32`                                                                         |

## Calibration & correction

| Feature                                   | AirGradient (stock)                    | MallocArray                                                                 | This repo                                                                                                                   |
| ----------------------------------------- | -------------------------------------- | --------------------------------------------------------------------------- | --------------------------------------------------------------------------------------------------------------------------- |
| PM measurement standard (µg/m³ vs US AQI) | 📱🔧 `pmStandard`                      | ➖                                                                          | ➖                                                                                                                          |
| PM2.5 EPA 2021 correction                 | 📱🔧 `corrections.pm02=epa_2021`       | ✅ applied                                                                  | ✅ applied, except with a Palas batch preset (see [PM2.5 correction](pm25.md))                                              |
| PM2.5 batch-specific (SLR) correction     | 📱🔧 `corrections.pm02=slr_*`          | ⚙️ `pm_2_5_scaling_factor` def 1 / `pm_2_5_intercept` def 0                 | ✅ select: None / 12 PMS5003 presets (ONE) · None / 7 PMS5003T presets (Open Air); def None                                 |
| PM2.5 custom scaling factor               | 📱🔧 `corrections.pm02.slr`            | ⚙️ `pm_2_5_scaling_factor`, def 1 (= 1.0×)                                  | ✅ number ×100: 0.001–200, def 100 (= 1.0×)                                                                                 |
| PM2.5 custom intercept                    | 📱🔧 `corrections.pm02.slr`            | ⚙️ `pm_2_5_intercept`, def 0                                                | ✅ number: −10 … 10, def 0                                                                                                  |
| PM update / publish interval              | ⚙️ (fixed)                             | 30 s, fixed; ⚙️ `pm_update_interval` (2 min) with the extended-life package | ⚙️ `pm_update_interval` 30 s / `pm_publish_interval` 60 s                                                                   |
| CO₂ manual calibration (400 ppm)          | 📱🔧 `co2CalibrationRequested`         | ✅ button                                                                   | ✅ button                                                                                                                   |
| CO₂ ABC enable / disable                  | 📱🔧 (via `abcDays`)                   | ✅ switch                                                                   | ✅ switch (def on)                                                                                                          |
| CO₂ ABC interval                          | 📱🔧 `abcDays` (0–200, def 8)          | ❌ not exposed (SenseAir default)                                           | ✅ select: 7 / 14 / 30 / 90 / 180 days, def 14                                                                              |
| CO₂ offset (ppm)                          | ❌                                     | ⚙️ `co2_offset`, def 0                                                      | ✅ number: −400 … 400, def 27                                                                                               |
| CO₂ pressure compensation                 | ❌                                     | ❌                                                                          | ✅ number 800–1100 hPa, def 1013.25 (no change); local pressure from HA scales the span above 400 ppm (+1.6 %/kPa, S8 spec) |
| Temp scale / offset                       | 📱🔧 `corrections.atmp`                | ❌ fixed compensation (Open Air), none (ONE)                                | ✅ scale 0.5–2.0 def 1.0 · offset −10 … 10 °C def 0                                                                         |
| Humidity scale / offset                   | 📱🔧 `corrections.rhum`                | ❌ fixed compensation (Open Air), none (ONE)                                | ✅ scale 0.5–2.0 def 1.0 · offset −20 … 20 % def 0                                                                          |
| Temp/humidity reset to defaults           | ➖                                     | ❌                                                                          | ✅ reset buttons                                                                                                            |
| Show compensated vs raw on device         | 📱🔧 `monitorDisplayCompensatedValues` | ➖ (both published)                                                         | ➖ (both published)                                                                                                         |
| VOC learning-time offset                  | 📱🔧 `tvocLearningOffset` (0–720 h)    | ⚙️ `voc_learning_time_offset_hours`, def 12 h (range 1–1000)                | ✅ select: 0.5 / 1 / 7 / 14 / 30 days, def 1 (after a restart)                                                              |
| NOx learning-time offset                  | 📱🔧 `noxLearningOffset` (0–720 h)     | ⚙️ `nox_learning_time_offset_hours`, def 12 h (range 1–1000)                | ✅ select: 0.5 / 1 / 7 / 14 / 30 days, def 1 (after a restart)                                                              |

## LED bar

| Feature                                  | AirGradient (stock)             | MallocArray                       | This repo                                                                                      |
| ---------------------------------------- | ------------------------------- | --------------------------------- | ---------------------------------------------------------------------------------------------- |
| LED bar on / off                         | 📱🔧 `ledBarMode=off`           | ✅ toggle                         | ✅ **Off** mode                                                                                |
| LED brightness                           | 📱🔧 `ledBarBrightness` (0–100) | ✅ slider 0–100 %, def 100        | ✅ slider 0–100 %, def 35                                                                      |
| Perceptual (gamma) brightness correction | ❌                              | ✅ ESPHome default (2.8)          | ✅ ESPHome default (2.8)                                                                       |
| Edge-fade / bar softening                | ❌                              | ✅ fade 0–100, def 20             | ✅ **LED Fade %** 0–100, def 15                                                                |
| Mode selectable **at runtime**           | 📱🔧 `ledBarMode`               | ❌ fixed by which `led_*` package | ✅ **LED Mode** select (11), def CO₂ Bar                                                       |
| CO₂ mode                                 | 📱🔧 `co2`                      | ⚙️ `led_co2.yaml`                 | ✅                                                                                             |
| PM2.5 mode                               | 📱🔧 `pm`                       | ⚙️ `led_pm25.yaml`                | ✅                                                                                             |
| VOC mode                                 | ❌                              | ⚙️ `led_tvoc.yaml`                | ✅                                                                                             |
| Combo (CO₂+PM2.5+VOC) modes              | ❌                              | ⚙️ `led_combo.yaml` (one layout)  | ✅ several layouts                                                                             |
| Graduated single-metric bar (fill)       | ✅ CO₂, PM2.5                   | ❌                                | ✅ CO₂ Bar / PM2.5 Bar                                                                         |
| Half-lit LED for sub-step resolution     | ❌                              | ❌                                | ✅ CO₂ Bar / PM2.5 Bar                                                                         |
| GO IAQS LED mode                         | 📱🔧 `iaqs` (3.6.6+)            | ❌                                | ✅                                                                                             |
| LED test sequence                        | 📱🔧 `ledBarTestRequested`      | ❌                                | ✅ **Test** mode                                                                               |
| HA notification overlay (leftmost LED)   | ❌                              | ❌                                | ✅ **Left LED Notification** switch — on until switched off; color, brightness (or follow bar) |
| Color thresholds                         | ❌ fixed                        | ⚙️ substitutions                  | ⚙️ substitutions                                                                               |
| LED refresh cadence                      | every 2.5 s                     | every 5 s                         | fixed **5 s tick, synced with the display** + instant repaint on control change                |

### LED bar scale & colours

The three firmwares treat the bar very differently:

- **AirGradient (stock)** — the bar **fills** LED by LED, in five fixed colour bands.
- **MallocArray** — the whole bar shows one colour along a continuous gradient. It does
  not fill; the outer LEDs fade out. Its default thresholds are higher.
- **This repo** — in the Bar and GO IAQS modes the bar **fills**; the other modes light
  a group of LEDs per sensor. Its default thresholds are lower. Colours move in small
  steps: 50 ppm for CO₂, 1.25 µg/m³ for PM2.5 and 25 for VOC.

**Where the bar reaches its top (purple) colour:**

| Metric | AirGradient (stock)                                | MallocArray                    | This repo                                    |
| ------ | -------------------------------------------------- | ------------------------------ | -------------------------------------------- |
| CO₂    | purple above 2000 ppm (8 of 11 LEDs, 9 above 3000) | no fill; purple at ≥ 4000 ppm  | all 11 lit at **≥ 1500 ppm** (100 ppm/LED)   |
| PM2.5  | purple above 125 µg/m³ (9 of 11 LEDs)              | no fill; purple at ≥ 201 µg/m³ | all 11 lit at **≥ 25 µg/m³** (2.5 µg/m³/LED) |

**CO₂ colour scale (ppm):**

| Colour      | AirGradient (stock) | MallocArray | This repo |
| ----------- | ------------------- | ----------- | --------- |
| 🟢 Green ≤  | 800                 | 400         | 600       |
| 🟡 Yellow ≤ | 1000                | 1000        | 900       |
| 🟠 Orange ≤ | 1500                | —           | 1000      |
| 🔴 Red ≤    | 2000                | 2000        | 1200      |
| 🟣 Purple   | > 2000              | ≥ 4000      | ≥ 1500    |

**PM2.5 colour scale (µg/m³):**

| Colour      | AirGradient (stock) | MallocArray | This repo |
| ----------- | ------------------- | ----------- | --------- |
| 🟢 Green ≤  | 9                   | 0           | 0         |
| 🟡 Yellow ≤ | 35                  | 11          | 5         |
| 🟠 Orange ≤ | 55                  | —           | 10        |
| 🔴 Red ≤    | 125                 | 56          | 15        |
| 🟣 Purple   | > 125               | ≥ 201       | ≥ 25      |

> In practice: as CO₂ rises, this repo is red at 1200 ppm, stock AirGradient above 1500
> ppm and MallocArray at 2000 ppm. For PM2.5, this repo is red at 15 µg/m³ and the other
> two around 56 µg/m³. The thresholds of both ESPHome firmwares can be changed with
> substitutions. The stock figures come from the firmware source.

## Display

| Feature                            | AirGradient (stock)                                                                                      | MallocArray                                                        | This repo                                                                                                           |
| ---------------------------------- | -------------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------ | ------------------------------------------------------------------------------------------------------------------- |
| OLED display                       | ✅                                                                                                       | ✅                                                                 | ✅                                                                                                                  |
| Brightness / contrast              | 📱🔧 `displayBrightness` (0–100)                                                                         | ✅ contrast slider 0–100, def 100                                  | ✅ **Display Contrast %** 0–100, def 35                                                                             |
| Page selectable **at runtime**     | ❌ one screen; its right column shows VOC and NOx, or the GO IAQS score when the LED bar is in that mode | ✅ a switch per page; rotates through those that are on            | ✅ **Display Page** dropdown, def AirGradient Default                                                               |
| Number of pages                    | 1                                                                                                        | 8 + blank + boot page                                              | 9 + Off + boot page                                                                                                 |
| On-screen clock                    | ❌                                                                                                       | ❌                                                                 | ✅ **AirGradient Default (Clock)** page — Home Assistant time top-right, humidity moves into the NOx slot           |
| Display refresh cadence            | every 2.5 s                                                                                              | ~1 s auto-refresh + **auto-rotates** pages every 5 s (`show_next`) | `update_interval: never` — redrawn on the shared **5 s tick**, selected page only (no rotation) + instant on change |
| Blank / off page (manual)          | 📱🔧 only `displayBrightness=0` (no blank page)                                                          | ✅ selectable **blank** page                                       | ✅ dedicated **Off** page (fills screen black)                                                                      |
| Automatic display off (e.g. night) | 📱 cloud schedule, or 🔧 your own automation that sets `displayBrightness` to 0                          | ✅ local — Home Assistant automation / ESPHome `time`              | ✅ local — Home Assistant automation / ESPHome `time`                                                               |
| Boot / splash page                 | ✅ (model, firmware version, serial number)                                                              | ✅ (MAC, config version, name)                                     | ✅ (model, MAC, firmware and ESPHome version)                                                                       |
| Temperature unit °C / °F           | 📱🔧 `temperatureUnit`                                                                                   | ✅ switch in Home Assistant, or a short button press               | ✅ select °C / °F (HA / web), def °C                                                                                |

> **Blank vs off, and auto-off.** Stock AirGradient has no dedicated blank/off page —
> the screen goes dark by setting `displayBrightness` to 0. The firmware has no schedule
> of its own: the cloud can send one, or a local automation can set the brightness with
> `PUT /config`, unless `configurationControl` is set to `cloud`. MallocArray exposes a
> selectable blank page and this repo adds a dedicated **Off** page (it fills the panel
> black); in both ESPHome firmwares the display runs entirely **locally**, so auto-off
> is driven by a Home Assistant automation or an on-device ESPHome `time` schedule with
> no cloud dependency.

> **Clock page.** **AirGradient Default (Clock)** is a variant of the default page, not
> a separate layout: the top-right humidity readout becomes a clock and humidity takes
> over the NOx cell. Time comes from Home Assistant over the native API
> (`packages/time_homeassistant.yaml`), so HA (2026.3 or newer) also supplies the
> timezone. The clock reads `--:--` until the first sync after a start; after that it
> keeps running while HA is briefly away. After an hour without HA the monitor restarts,
> and it needs HA again to set the clock. ONE only; the Open Air has no display.

## Physical button

| Feature                                             | AirGradient (stock) | MallocArray | This repo                     |
| --------------------------------------------------- | ------------------- | ----------- | ----------------------------- |
| Short press → toggle °C / °F                        | ❌                  | ✅          | ❌ (unit via HA / web select) |
| Hold 1–5 s → CO₂ manual calibration                 | ❌                  | ✅          | ✅                            |
| Hold ~8 s → factory reset                           | ✅                  | ❌          | ✅                            |
| Double-click → firmware update                      | ❌                  | ❌          | ✅ check + install            |
| Held or pressed at startup → LED test, offline mode | ✅                  | ❌          | ❌                            |

## In short

- **AirGradient (stock)** is configured from AirGradient's dashboard, its local API or
  Home Assistant's AirGradient integration.
- **MallocArray** brings the monitor to ESPHome, with part of the settings live and the
  others (LED layout, thresholds, CO₂ offset, learning offsets) in YAML.
- **This repo** makes most of those live as well. LED colour thresholds are still in
  YAML.
