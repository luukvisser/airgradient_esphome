# Packages

This repository uses ESPHome's
[packages](https://esphome.io/guides/configuration-types.html#packages) feature. Each
file under `packages/` is a self-contained unit of configuration. The device YAML
(`airgradient-one.yaml`, `airgradient-open-air.yaml` or
`airgradient-open-air-o-1ppt.yaml`) composes them via `!include`.

Most packages expose **substitutions** so you can override defaults in your device YAML
without editing the package itself.

---

## Board & hardware

### `airgradient_esp32-c3_board.yaml`

Sets the ESP32-C3 DevKit M1 board target with the ESP-IDF framework, and declares the
three hardware buses used by the AirGradient ONE:

| Bus    | Pins                   | Connected to         |
| ------ | ---------------------- | -------------------- |
| UART 0 | RX: GPIO0, TX: GPIO1   | SenseAir S8 (CO2)    |
| UART 1 | RX: GPIO20, TX: GPIO21 | PMS5003 (PM2.5)      |
| I2C    | SDA: GPIO7, SCL: GPIO6 | SHT40, SGP41, SH1106 |

### `watchdog.yaml`

Pulses a hardware watchdog pin every 2.5 minutes. If the pulse is missed for ~5 minutes
the watchdog IC resets the ESP. Installed on AirGradient ONE, Open Air and the O-1PPT.

### `diagnostic_esp32.yaml`

Exposes free heap memory, CPU temperature, and ESPHome loop time as diagnostic sensors.
Useful for monitoring resource pressure during development.

### `button_factory_reset.yaml`

Adds a button entity that erases all NVS/preferences storage and reboots. Use this if
you see persistent warnings about being unable to save preferences.

### `captive_portal.yaml`

Configures a fallback Wi-Fi AP with a captive portal so the device can be re-provisioned
without reflashing when Wi-Fi credentials change.

### `security.yaml`

Security and recovery baseline shared by every device:

- **Encrypted Home Assistant connection.** The native API uses Noise encryption
  (`api: encryption: {}`) with **no key baked in**: the prebuilt firmware is shared by
  every device. Until a key is set, the device still accepts unencrypted connections, so
  an existing Home Assistant entry keeps working. Home Assistant sets a per-device key
  (on adoption, or when you add the key to an existing entry); from then on only
  encrypted connections are accepted, and only a factory reset clears the key. Until a
  key is set, **any** client on the network could set it (and then upload firmware), so
  set it promptly.
- `api: reboot_timeout: 1h` (ESPHome's default is 15 min), **only once Home Assistant
  has adopted the device** (it holds a key): a device used without Home Assistant never
  reboots for lack of an API client. Re-evaluated at boot and on every API connection.
- `safe_mode: num_attempts: 5` (ESPHome's default is 10), so a bad update falls back to
  the recovery firmware after 5 failed boots instead of 10.
- **Verified HTTPS** (`verify_ssl: true`) against
  [`certs/airgradient-ca-bundle.pem`](packages/certs/airgradient-ca-bundle.pem) only:
  AirGradient's private root CA for `hw.airgradient.com` (the same root AirGradient's
  own firmware pins) and the public roots GitHub Pages uses or may move to, for the
  update manifest and firmware. ESPHome has a single `http_request` component, so one
  trust list serves both hosts. `scripts/check_ca_bundle.sh` checks that both hosts
  still chain to the bundle and that no root expires within a year; CI runs it when the
  bundle changes and every week.

### `update_check_interval.yaml`

Adds an **Update Check Interval** select that sets how often the device checks GitHub
Pages for new firmware: Off, every 6 hours, every 24 hours (default) or weekly. The
choice is restored after a reboot. Manual checks always work: the update entity in Home
Assistant, the **Firmware Update Check** button, or double-clicking the config button.
Requires an `update:` component with id `firmware_update` in the device YAML.

### `switch_network_services.yaml`

Adds config switches to turn off network services that are not needed once the device is
adopted in Home Assistant, reducing attack surface and network noise:

| Switch           | When off                                                                                                        |
| ---------------- | --------------------------------------------------------------------------------------------------------------- |
| Web Server       | Stops the HTTP listener on port 80. Turning it back on is always allowed.                                       |
| Bluetooth        | Stops the BLE stack (Improv Wi-Fi provisioning); Wi-Fi gets the radio.                                          |
| OTA Updates      | Random password on the ESPHome OTA port: plaintext uploads fail. Uploads encrypted with the API key still work. |
| Fallback Hotspot | No access point + captive portal when Wi-Fi is lost; keeps retrying Wi-Fi.                                      |

A **Web Password** field sets an optional per-device password for the web page and its
REST API (digest auth, username `admin`). Empty (the default) means no password. It can
only be changed while Home Assistant is connected and is shown as `********`, so the
password never ends up in Home Assistant's history. With a password set, use
`curl --digest -u admin:<password> http://<ip>/sensor/<id>`. A factory reset clears it.

All switches default to on and keep their state across reboots. The native API is never
affected, so the services can always be re-enabled from Home Assistant. Firmware updates
through the **Firmware Update** entity (GitHub Pages) keep working with OTA Updates off.

- **Only changeable while Home Assistant is connected.** A device used without Home
  Assistant cannot lock itself out, and nobody can flip them through the open web page.
  While Home Assistant is connected the web page can still change them, so set a Web
  Password or turn the web server off for full protection. Turning the web server back
  **on** is always allowed. A refused change is logged as a warning; the web page may
  keep showing the toggle in the position you clicked until you reload it.
- **Turn OTA Updates off once Home Assistant has set the API key.** While it is on (the
  default), the ESPHome OTA port accepts uploads without a password, as in stock
  ESPHome, so anyone on your network can flash firmware. It stays on by default because
  ESPHome dashboard adoption uploads its own build that way. With it off, uploads
  encrypted with the API key and the **Firmware Update** entity keep working.
- **Tip: turn Bluetooth off once the device is set up.** While Bluetooth is on, Wi-Fi
  and Bluetooth share the radio in time slices. After a Bluetooth toggle the Wi-Fi power
  save mode is re-applied (requires [`wifi_power_save.yaml`](#wifi_power_saveyaml)).
- **Fallback Hotspot:** first-time setup (no Wi-Fi configured) always gets the hotspot.
  Turning it off does not stop a hotspot that is already running; it closes once Wi-Fi
  reconnects. While the hotspot is active, the captive portal reopens port 80 regardless
  of the Web Server switch. Turning the switch back on restores the hotspot delay from
  the `fallback_ap_timeout_ms` substitution (90 s by default), the same value
  `wifi: ap: ap_timeout:` uses.

### `wifi_power_save.yaml`

Adds a **Wi-Fi Power Save** select for the radio's power saving: **Off (full power)**,
the default and the most reliable for Home Assistant, the web page and cloud uploads;
**Light**; or **High** (lower power, slower to receive). It applies immediately, is
restored after a reboot and can be changed without Home Assistant. The device YAML's
`wifi: power_save_mode: none` is only the default before the select is restored.

While Bluetooth is on, Wi-Fi and Bluetooth share the radio in time slices, so even "Off"
is not fully awake. The hidden diagnostic sensor **Wi-Fi Power Save (actual)** shows the
mode the radio reports (enable it in Home Assistant to see it); a failure to apply the
mode is logged as an `esp_wifi_set_ps failed` warning. Requires a `wifi:` component with
id `wifi_client`.

### `config_button.yaml`

Wires the physical button (GPIO9, strapping pin) to two gestures (three with
`config_button_co2.yaml`, below):

- **Hold ~8 s** — factory reset (wipes preferences and restarts); a warning is logged at
  2 s so the hold can be released to cancel.
- **Double-click** — check for a firmware update and install it if a newer version is
  available (downloads, flashes, and reboots; a no-op when already up to date). Uses the
  `firmware_update` component from the device YAML.

A short single tap performs no action. The temperature display unit (°C / °F) is changed
with the **Display Temperature Unit** select in Home Assistant / the web UI, not the
button.

### `config_button_co2.yaml`

Adds the third gesture to the config button, for monitors with a SenseAir S8: **hold 1–5
s, then release** starts the CO₂ manual baseline calibration (position the device
outdoors or near an open window for 5+ minutes first). Included next to
`config_button.yaml` by the ONE and the Open Air; the O-1PPT has no CO₂ sensor and
leaves it out.

---

## Sensors

### `sensor_pms5003.yaml`

Plantower PMS5003 particulate sensor (PM2.5, PM10, PM1.0, PM0.3 count).

The sensor is polled every 30 s (fan runs continuously) and PM readings are averaged and
published every 60 s via `throttle_average` filters. Stopping the fan between readings
causes unstable spin-up readings.

An EPA correction algorithm is applied, except with a Batch Preset that uses
AirGradient's Palas factor: up to 25 µg/m³, calculated from the particle count, that
factor already matches a reference instrument, and from 31 µg/m³ up PM2.5 is the raw
sensor value, as in AirGradient's firmware. Between 25 and 31 it moves gradually from
the one to the other. Below 30 µg/m³ the EPA result is never higher than the measured
value, so that PM2.5 runs down to 0 without a jump. Per-device calibration controls are
exposed:

```yaml
substitutions:
  pm_update_interval: "30s"
  pm_publish_interval: "60s"
```

A **Batch Preset** select lets you apply AirGradient's published batch-specific scaling
factors (post-2023-10-30 batches) without manual tuning. An **Intercept** number and
**Scaling Factor** number allow fully custom calibration. The EPA correction is applied
to values typed by hand, also while a Palas preset is selected, unless they are that
preset's own factor (also rounded to three decimals) with intercept 0. So type a
Plantower factor, never a Palas one. With batch correction on, PM2.5 is unknown until
the first PM0.3 count arrives after a restart.

Reports: PM2.5 (corrected), PM2.5 Raw, PM10, PM1.0, PM0.3 particle count, PM2.5 AQI.

### `sensor_pms5003t.yaml`

Plantower PMS5003T variant that adds temperature and humidity outputs alongside PM
measurements. Includes AirGradient's enclosure compensation for the Open Air housing.
Same 30 s / 60 s readout cadence and calibration controls as `sensor_pms5003.yaml`.

Used on the AirGradient Open Air in place of `sensor_pms5003.yaml` +
`sensor_sht40.yaml`.

### `sensor_pms5003t_2.yaml`

The second Plantower PMS5003T of the dual-PM Open Air (O-1PPT). It sits on the UART the
other Open Air has for its CO₂ sensor (GPIO0/1, id `senseair_co2_uart`) and has the same
outputs as `sensor_pms5003t.yaml` with `_2` after the id and "(2)" in the name. It uses
the first sensor's PM2.5 settings (**Batch Preset**, **Scaling Factor**, **Intercept**)
and the same intervals; temperature and humidity have their own scale and offset numbers
and reset buttons, named **PMS5003T (2) …**. The pmsx003 component never publishes NaN,
so every output turns to NaN after `pm_dead_after` (150 s) without a new value: a sensor
that falls silent drops out of the averages (with the averaging before it, after 2.5 to
5.5 minutes). Keep `pm_dead_after` at least 2.5 times `pm_update_interval` and
`pm_publish_interval`. Used together with `sensor_pms5003t.yaml`; the device renames the
entities of sensor 1 to "(1)" and gives them the same timeout.

### `sensor_pm25_dual_avg.yaml`

The average of the two PMS5003T sensors: PM1.0, PM2.5 (the corrected values), PM10.0,
temperature and humidity, with the plain names. When one sensor does not report, the
other one's value is used; a sensor that has sent nothing for 2.5 to 5.5 minutes
(`pm_dead_after` plus the averaging) counts as not reporting. The averages are templates
that run every `pm_publish_interval`, so the PM2.5 average (which follows the PM2.5
template, itself a template) can show a sensor's new averaged value up to two minutes
late. The names are the plain ones of `sensor_pms5003t.yaml`, so a device must rename
sensor 1's entities. Automations should follow these. Used by the O-1PPT, which also
points the **PM2.5 AQI** and the SGP41's compensation at the averages.

### `sensor_pm25_aqi.yaml`

US EPA air quality index (2024 limits) from the corrected PM2.5, without PM10. Both
PMS5003 packages include it, so you do not add it yourself. It follows the EPA rule:
PM2.5 is truncated to one decimal, the index is a whole number, and above 500 (325.4
µg/m³) it goes on. The rule is meant for a 24-hour average; this index uses the current
PM2.5. It updates together with PM2.5, and is unknown while PM2.5 is.

### `sensor_s8.yaml`

SenseAir S8 NDIR CO2 sensor.

Reports CO2 concentration. Exposes controls for:

- **CO2 offset** — ppm added to every reading (default +27 for new devices). The S8's
  calibration target is a fixed 400 ppm, while outdoor air is now about 425–430 ppm.
- **Pressure compensation** — local air pressure in hPa. The S8 reads 1.6 % high per kPa
  above 101.3 kPa and does not correct for it. Only the part of the reading above 400
  ppm is scaled, because ABC and background calibration already pin fresh air to 400 ppm
  at the local pressure. The default 1013.25 hPa leaves readings unchanged. The value is
  not stored on the device, so push it from Home Assistant.

  Use **station pressure** (what a sensor in the room measures, e.g. an Aqara T1 or a
  BME280), not the sea-level-adjusted pressure most weather integrations report. Replace
  both entity IDs with your own; the second one depends on the device's friendly name:

  ```yaml
  automation:
    - alias: "Push pressure to AirGradient CO2 compensation"
      triggers:
        - trigger: state
          entity_id: sensor.aqara_t1_pressure
        - trigger: homeassistant
          event: start
        - trigger: state # the device restarted and lost the value
          entity_id: number.ag_one_senseair_s8_co2_pressure_compensation
          from: unavailable
      conditions:
        - condition: template # skip 'unavailable'/'unknown' and out-of-range values
          value_template: >
            {{ states('sensor.aqara_t1_pressure') | is_number and
               800 <= states('sensor.aqara_t1_pressure') | float <= 1100 }}
      actions:
        - action: number.set_value
          target:
            entity_id: number.ag_one_senseair_s8_co2_pressure_compensation
          data:
            value: "{{ states('sensor.aqara_t1_pressure') | float | round(1) }}"
  ```

- **ABC interval** — Automatic Baseline Correction period (7, 14, 30, 90, or 180 days;
  default 14). Each period the sensor nudges its **lowest** reading towards 400 ppm, by
  at most about 30–50 ppm. Pick a period in which the room is properly aired out at
  least once; otherwise ABC slowly drags all readings too low.
- **ABC on/off switch** — disable ABC entirely if the device rarely sees
  outdoor-equivalent air. The interval and switch are written to the sensor at boot and
  on change, and only when the sensor holds a different value. A failed write is retried
  once after 5 s.
- **ABC Period (Sensor)** — diagnostic showing the period actually stored in the S8
  (e.g. `14 days`, `Paused`, or `No response`), read back after every change and once a
  day. If it differs from the ABC interval / switch, the sensor did not accept the
  change; toggling the setting or rebooting retries it.
- **Manual calibration button** — sets the current reading to 400 ppm in one step. Put
  the device in steady fresh air for 5+ minutes first. The result appears 70 s later in
  **Calibration Result**: `OK`, `Skipped by sensor` (the S8 refuses when the CO2 level
  is still changing) or `No response`.

### `sensor_sgp41.yaml`

Sensirion SGP41 MOX sensor. Reports VOC index (0–500) and NOx index (0–500) using
Sensirion's gas index algorithm with temperature/humidity compensation from the SHT40
(or the PMS5003T; the O-1PPT uses the average of its two).

The algorithm learning-time offsets are exposed as selects (separate VOC and NOx
controls), configured in **days**: 0.5, 1, 7, 14, or 30 (default 1). Internally each
maps to Sensirion's `learning_time_offset_hours` (× 24; the algorithm forgets past
events after roughly twice the learning time). A longer value makes the index baseline
more stable but slower to adapt; a shorter value tracks daily changes more closely. A
change takes effect at the **next restart**: the sensor only loads its tuning during
start-up. All other tuning parameters are Sensirion's defaults.

### `sensor_sht40.yaml`

Sensirion SHT40 temperature and humidity sensor (I2C address 0x44).

Raw readings are passed through independent linear correction filters. Per-axis
calibration controls are exposed to Home Assistant and the web UI:

| Control            | Default | Range        |
| ------------------ | ------- | ------------ |
| Temperature scale  | 1.0     | 0.5 – 2.0    |
| Temperature offset | 0.0 °C  | −10 – +10 °C |
| Humidity scale     | 1.0     | 0.5 – 2.0    |
| Humidity offset    | 0.0 %   | −20 – +20 %  |

Reset buttons restore each axis to factory defaults (scale 1.0, offset 0.0).

### `sensor_go_iaqs.yaml`

Calculates the GO IAQS Starter Score (Global Open Indoor Air Quality Score) entirely
on-device from PM2.5 and CO2 readings. Score runs 0–10 (10 = excellent, 0 = unhealthy).

Categories:

| Score | Category  |
| ----- | --------- |
| 8–10  | Good      |
| 4–7   | Moderate  |
| 0–3   | Unhealthy |

The score is the minimum of the per-pollutant subscores (PM2.5 and CO2). When both
subscores are equal and ≤ 7, a −1 synergetic deduction applies. Also emits a **GO IAQS
Summary** text sensor with the category string.

### `sensor_wifi.yaml`

Reports Wi-Fi signal strength (RSSI, dBm). Values are always negative; closer to zero
means stronger signal.

### `sensor_uptime.yaml`

Reports device uptime in seconds since last boot.

---

## Display

### `display_sh1106_multi_page.yaml`

SH1106 128×64 OLED display with ten independently switchable pages plus a boot page. The
active page is selected via the **Display Page** dropdown in Home Assistant or the web
UI:

| Option (name)               | Contents                                                                                         |
| --------------------------- | ------------------------------------------------------------------------------------------------ |
| AirGradient Default ★       | Compact all-in-one: temp, humidity, CO2 (large), PM2.5 (large), VOC, NOx                         |
| AirGradient Default (Clock) | Same as AirGradient Default, but a clock replaces humidity (top-right) and humidity replaces NOx |
| Env Summary                 | CO2 · PM2.5 · Temperature · Humidity                                                             |
| VOC Summary                 | CO2 · PM2.5 · VOC · NOx                                                                          |
| CO2 & PM2.5                 | CO2 and PM2.5 in large type                                                                      |
| Temp & Humidity             | Temperature and humidity in large type                                                           |
| VOC & NOx                   | VOC index and NOx in large type                                                                  |
| Combo                       | Temp, humidity, PM2.5, CO2, VOC, NOx, AQI                                                        |
| Large Numbers               | CO2, humidity, PM2.5, temp in the largest font (no units)                                        |
| Off                         | Display off                                                                                      |
| _(Boot — startup only)_     | Model, MAC address, firmware and ESPHome version; auto-dismissed after 10 s                      |

★ default on first boot

Additional controls:

- **Display Contrast %** slider (0–100) — dims the OLED.
- **Display Temperature Unit** select — °C or °F.

The **AirGradient Default (Clock)** option renders the same page as **AirGradient
Default** with two cells swapped, driven by the `clock_option`, `clock_format`,
`clock_time_id` and `humidity_label` substitutions at the top of the package. It needs a
time source — see [`time_homeassistant.yaml`](#time_homeassistantyaml) — and shows
`--:--` until the first sync.

Uses eight bitmap fonts (Open Sans regular + bold, sizes 10–34 pt).

---

## LED indicators

### `led.yaml`

Base package for the WS2812 RGB LED strip (11 LEDs, GPIO10). Must be included before any
`led_*.yaml` mode package.

Exposes:

- **LED Brightness %** slider (0–100) with ESPHome's default gamma correction (2.8).
- **LED Fade %** slider (0–100) — dims the outer LEDs of each segment relative to the
  centre, softening the bar edges.

### `led_combo.yaml`

Multi-mode indicator. Depends on `led.yaml`. Adds a **LED Mode** selector with eleven
options (default: **CO2 Bar**):

| Mode                 | Behaviour                                                                  |
| -------------------- | -------------------------------------------------------------------------- |
| **5CO2+5PM2.5+1VOC** | LEDs 0–4: CO₂ · LEDs 5–9: PM2.5 · LED 10: VOC                              |
| **5CO2+5PM2.5**      | LEDs 0–4: CO₂ · LEDs 5–9: PM2.5 · LED 10: off                              |
| **5CO2+3PM25+1VOC**  | LEDs 0–4: CO₂ · LEDs 5–7: PM2.5 · LED 9: VOC · LEDs 8 and 10: off          |
| **CO2**              | All 11 LEDs: CO₂                                                           |
| **PM2.5**            | All 11 LEDs: PM2.5                                                         |
| **VOC**              | All 11 LEDs: VOC index                                                     |
| **CO2 Bar** ★        | Bar fills right→left; 1 LED < 600 ppm → 11 at ≥ 1 500 ppm (100 ppm/LED)    |
| **PM2.5 Bar**        | Bar fills right→left; 1 LED < 2.5 µg/m³ → 11 at ≥ 25 µg/m³ (2.5 µg/m³/LED) |
| **GO IAQS**          | Bar fills right→left from score 0–10; LED 10 always off                    |
| **Test**             | All 11 LEDs white at full brightness                                       |
| **Off**              | Strip off                                                                  |

★ default on first boot

Color thresholds are configurable via substitutions:

```yaml
substitutions:
  co2_green: "600"
  co2_yellow: "900"
  co2_orange: "1000"
  co2_red: "1200"
  co2_purple: "1500"
  # PM2.5 thresholds (compressed to 0–25 µg/m³ range; shared by every PM2.5 view):
  pm_2_5_bar_green: "0"
  pm_2_5_bar_yellow: "5"
  pm_2_5_bar_orange: "10"
  pm_2_5_bar_red: "15"
  pm_2_5_bar_purple: "25"
  voc_green: "175"
  voc_yellow: "225"
  voc_orange: "300"
  voc_red: "375"
  voc_purple: "475"
```

It also adds a **left LED notification override** — a Home-Assistant-controllable
overlay that lights the leftmost LED (index 0) on top of any mode while it is switched
on:

- **Left LED Notification** switch — ON lights LED 0, OFF returns it to normal (HA calls
  `switch.turn_on` / `switch.turn_off`). No timer; restored after a reboot (default
  off).
- **Left LED Notification Color** light — color-wheel picker, default white (hue only).
- **Left LED Notification Brightness %** number — 0–100 %, default 100 %, decoupled from
  **LED Brightness %** so the overlay can be full brightness on a dimmed bar.
- **Left LED Notification Follow LED Brightness** switch — when on, the overlay tracks
  the bar's **LED Brightness %** instead of the slider (default off). Overlay is a no-op
  while **LED Mode** is Off.

---

## Integrations

### `airgradient_api_esp32-c3.yaml`

Uploads sensor readings to the
[AirGradient Dashboard](https://app.airgradient.com/dashboard) every 1 minute via HTTPS.
A boot POST is sent on startup.

Includes an **Upload to AirGradient Dashboard** toggle switch so data upload can be
disabled without reflashing.

Requires the device's MAC-based serial number to be registered in the AirGradient
account.

### `airgradient_api_dual_pm.yaml`

The upload of the dual-PM Open Air, in the shape AirGradient's own firmware sends for
it, with a subset of its fields (no setpoints, other particle counts or sensor firmware
versions, and no range checks beyond leaving out unknown values): the mean of the two
sensors' raw values for PM, temperature and humidity, and each sensor's own values under
`channels` (`1` is the sensor on GPIO20/21, `2` the one on GPIO0/1). A sensor that does
not report is left out, and there is no CO₂ value. It replaces only the payload of
`airgradient_api_esp32-c3.yaml`; the upload itself is the same.

### `time_homeassistant.yaml`

Time source (`id: ha_time`) for the on-screen clock, using the native ESPHome API. Once
the device is adopted into Home Assistant it receives both the current time and HA's
configured timezone automatically, so there is no device-side timezone setting. Only
needed by devices that use the **AirGradient Default (Clock)** display page — included
by `airgradient-one.yaml`, not by the display-less Open Air.
