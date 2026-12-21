# Contributing

Thank you for your interest in contributing. This guide covers the development
environment, conventions, and the process for common contribution types.

---

## Repository layout

```
.
├── devices.yaml                    # registry: one entry per releasable device
├── airgradient-one.yaml            # ESPHome config for the ONE
├── airgradient-open-air.yaml       # ESPHome config for the Open Air
├── airgradient-open-air-o-1ppt.yaml # ESPHome config for the Open Air with two PM sensors
├── packages/
│   ├── airgradient_esp32-c3_board.yaml    # ESP32-C3 board + UART/I2C pin config
│   ├── led.yaml                           # WS2812 LED strip base (brightness, fade)
│   ├── led_combo.yaml                     # 11-LED strip: eleven selectable modes
│   ├── display_sh1106_multi_page.yaml     # multi-page OLED with a page select
│   ├── sensor_pms5003.yaml                # PM2.5 (PMS5003, with EPA / batch correction)
│   ├── sensor_pms5003t.yaml               # PM2.5 + temp/humidity variant (PMS5003T)
│   ├── sensor_pms5003t_2.yaml             # second PMS5003T (O-1PPT)
│   ├── sensor_pm25_dual_avg.yaml          # averages of the two PMS5003T (O-1PPT)
│   ├── sensor_pm25_aqi.yaml               # US AQI, included by both PM2.5 packages
│   ├── sensor_s8.yaml                     # CO2 (SenseAir S8)
│   ├── sensor_sgp41.yaml                  # VOC + NOx (SGP41)
│   ├── sensor_sht40.yaml                  # Temperature + humidity (SHT40)
│   ├── sensor_go_iaqs.yaml                # GO IAQS score (0–10) from CO2 + PM2.5
│   ├── airgradient_api_esp32-c3.yaml      # AirGradient dashboard upload
│   ├── airgradient_api_dual_pm.yaml       # upload payload with two PM sensors (O-1PPT)
│   ├── diagnostic_esp32.yaml              # Free memory, CPU temp, loop time
│   ├── watchdog.yaml                      # Hardware watchdog pulse
│   ├── config_button.yaml                 # button: reset, update
│   ├── config_button_co2.yaml             # button: hold 1-5 s for CO2 calibration
│   ├── captive_portal.yaml                # Fallback Wi-Fi AP + captive portal
│   ├── button_factory_reset.yaml          # Factory-reset button
│   ├── sensor_wifi.yaml                   # Wi-Fi RSSI sensor
│   ├── sensor_uptime.yaml                 # Device uptime sensor
│   ├── security.yaml                      # API encryption, safe mode, verified HTTPS
│   ├── switch_network_services.yaml       # switches for web server, BLE, OTA, hotspot
│   ├── time_homeassistant.yaml            # time for the clock page
│   ├── update_check_interval.yaml         # how often to look for new firmware
│   ├── wifi_power_save.yaml               # Wi-Fi power-save select
│   └── certs/airgradient-ca-bundle.pem                # trusted roots for HTTPS
├── docs/
│   ├── led.md                      # LED indicator reference
│   ├── display.md                  # Display pages reference
│   ├── firmware.md                 # Installing, securing, OTA + published URLs
│   ├── pm25.md                     # PM2.5 correction and batch presets
│   ├── home-assistant.md           # how the ONE looks in Home Assistant
│   ├── comparison.md               # comparison with the other two firmwares
│   └── images/
│       ├── display/                # display pages, drawn by render_previews
│       ├── home-assistant/         # pictures taken by ha_screenshots
│       └── led/                    # LED modes, drawn by render_previews
├── scripts/
│   ├── build_manifest.py           # writes per-device manifest.json
│   ├── render_previews/            # draws the display and LED images in docs/images
│   ├── ha_screenshots/             # takes the pictures in docs/images/home-assistant
│   ├── check_ca_bundle.sh          # checks that both hosts chain to the bundle
│   └── build_landing_page.py       # rebuilds the Pages index listing every device
├── tests/host/                     # runs the sensor lambdas on a computer, see its README
├── pyproject.toml                  # pins esphome + pyyaml
├── .github/workflows/
│   ├── build-firmware.yml          # tag-driven build + release + Pages
│   ├── ca-bundle.yml               # weekly check of the trusted roots
│   ├── host-tests.yml              # runs tests/host
│   ├── pre-commit.yml              # formatting and lint
│   └── validate.yml                # PR-time config validation, matrixed
└── README.md
```

---

## Development environment

```bash
git clone https://github.com/luukvisser/airgradient_esphome.git
cd airgradient_esphome

uv sync                        # creates .venv and installs esphome + pyyaml
source .venv/bin/activate      # Windows: .venv\Scripts\activate
```

Validate a config without building firmware:

```bash
esphome config airgradient-one.yaml
```

After changing a lambda in a sensor package, run the [host tests](tests/host/README.md),
as CI does:

```bash
tests/host/run.sh
```

Build firmware locally:

```bash
esphome compile airgradient-one.yaml
```

Build and flash over USB or OTA:

```bash
esphome run airgradient-one.yaml
```

### See display and LED changes without a monitor

```bash
scripts/render_previews/run.sh /tmp/preview            # example readings
CO2=1400 PM25=80 scripts/render_previews/run.sh /tmp/preview
```

This draws every display page and LED mode with the code in `packages/` and puts them
together in `/tmp/preview/overview.png`. A run takes about 10 seconds after the first
one. See [its README](scripts/render_previews/README.md).

---

## Repository conventions

### YAML ordering

Within every device YAML and package, follow this top-level key order:

1. `substitutions`
2. `esphome`
3. `logger`
4. `api`
5. `ota`
6. `http_request`
7. `update`
8. `wifi` / `network`
9. `captive_portal` / `improv_ble` / `improv_serial`
10. `web_server`
11. `dashboard_import`
12. Component sections (`sensor`, `binary_sensor`, `button`, `number`, `select`,
    `switch`, `light`, …)
13. `script` / `interval` / `globals`
14. `packages` (device YAMLs, and a package that includes another one)

Within a component list, sort entities by their `id` or `name` alphabetically where the
ordering has no semantic meaning.

### Naming

| Thing                 | Convention        | Example                  |
| --------------------- | ----------------- | ------------------------ |
| Device slug           | `kebab-case`      | `airgradient-one`        |
| Package file          | `snake_case.yaml` | `sensor_sht40.yaml`      |
| Entity `id`           | `snake_case`      | `co2`, `led_brightness`  |
| Entity `name`         | Title Case        | `"Carbon Dioxide"`       |
| Substitution key      | `snake_case`      | `pm_2_5_scaling_factor`  |
| Web server group `id` | `grp_<category>`  | `grp_sensors`, `grp_co2` |
| Sorting weight        | multiples of 10   | 10, 20, 30 …             |

### Package structure

- One package per concern (one sensor, one display, one LED mode).
- Declare `substitutions` at the top of the package with sensible defaults so the
  package works standalone.
- Use `!extend` rather than redefining top-level IDs that another package owns.
- Assign every entity to a `web_server.sorting_group_id` so the built-in web UI stays
  organized.
- Set `entity_category: config` on calibration controls, `entity_category: diagnostic`
  on debug-only entities, and leave it empty for primary measurement sensors.

### Commits

Use the conventional format: `type: short description`

| Type       | When to use                                      |
| ---------- | ------------------------------------------------ |
| `feat`     | New package or feature                           |
| `fix`      | Bug fix                                          |
| `refactor` | Internal restructuring with no functional change |
| `docs`     | README, docs/, packages.md, or inline comments   |
| `ci`       | Workflow file changes                            |
| `chore`    | Dependency bumps, tooling                        |

Keep the subject line under 72 characters. Add a body when the "why" isn't obvious from
the diff.

---

## Adding a new package

1. Create `packages/<name>.yaml`.
2. Put a brief comment at the very top explaining what the package does and what
   hardware/software it depends on.
3. Declare default substitutions at the top so the package documents its own knobs.
4. Add the package to `packages.md` under the appropriate category.
5. Include it in `airgradient-one.yaml` (or the relevant device YAML) and open a PR.

The `Validate configs` workflow validates the full device config on your PR; it does not
compile it.

---

## Adding a new device

1. Add an entry to `devices.yaml`:
   ```yaml
   - slug: my-device
     name: "My Device"
     yaml: my-device.yaml
     chip_family: "ESP32-C3"
     node_name: my-device
     description: "One-line description."
   ```
2. Create `my-device.yaml` — the easiest starting point is copying
   `airgradient-one.yaml` and updating:
   - `substitutions.name` → must match `node_name` above
   - `substitutions.friendly_name`
   - `esphome.project.name` → globally unique, e.g. `luukvisser.my-device`
   - `esphome.project.version` → start at `1.0.0`
   - `update.http_request.source` →
     `https://luukvisser.github.io/airgradient_esphome/my-device/manifest.json`
   - `dashboard_import.package_import_url` → point at the new YAML
   - `packages:` → select the packages appropriate for the new hardware
3. Open a PR. CI will validate the config automatically.
4. After merge, tag the first release:
   ```bash
   git tag my-device/v1.0.0
   git push origin my-device/v1.0.0
   ```

---

## Cutting a release

1. Bump `esphome.project.version` in the device YAML.
2. Update `substitutions.config_version` to match (if present).
3. Commit with `chore(my-device): bump version to X.Y.Z`.
4. Tag and push:
   ```bash
   git tag my-device/vX.Y.Z
   git push origin my-device/vX.Y.Z
   ```

The `Build & Release Firmware` workflow validates the version, compiles firmware,
publishes to GitHub Pages, and cuts a GitHub Release automatically. Pre-release tags
(containing a `-`) are not pushed to the OTA manifest so fielded devices are not offered
them. Devices only check for updates; they install when the user asks (Home Assistant
update entity or config-button double-click).

### What the pipeline does

```mermaid
graph TD
    TAG["git tag slug/vX.Y.Z<br/>git push origin slug/vX.Y.Z"]

    TAG --> resolve

    subgraph resolve["1 · Resolve"]
        R1["Parse slug + version from tag"]
        R2["Look up device in devices.yaml"]
        R3["Assert YAML project.version == tag version"]
    end

    resolve --> build

    subgraph build["2 · Build"]
        B1["esphome compile device.yaml"]
        B2["Stage factory.bin + ota.bin + MD5"]
    end

    build --> publish
    build --> release

    subgraph publish["3 · Publish  (stable tags only)"]
        P1["Overlay manifest.json → gh-pages/slug/"]
        P2["Versioned + latest firmware binaries"]
        P3["Rebuild index.html landing page"]
    end

    subgraph release["4 · GitHub Release  (all tags)"]
        RL1["Generate changelog since last slug tag"]
        RL2["Create Release + attach binaries"]
    end
```

---

## Made for ESPHome requirements

The firmware is designed to meet the
[Made for ESPHome](https://esphome.io/guides/made_for_esphome/) requirements. Keep these
in place when you change or add a device:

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

## Pull request checklist

- [ ] `esphome config <device>.yaml` passes locally
- [ ] If a new package was added: `packages.md` updated
- [ ] If the device YAML changed: `project.version` bumped (or a note explaining why
      not)
- [ ] If a display page or LED mode changed: images redrawn with
      `scripts/render_previews/run.sh` (needs Docker)
- [ ] If an entity of the ONE changed: pictures retaken with
      `scripts/ha_screenshots/run.sh` (needs Docker)
- [ ] Commit messages follow the conventional format
- [ ] No secrets, API keys, or hardcoded IP addresses in any tracked file
