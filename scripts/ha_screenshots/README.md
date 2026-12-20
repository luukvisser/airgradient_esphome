# Take pictures of the monitor in Home Assistant

Makes the pictures in `docs/images/home-assistant` without a monitor and without your
own Home Assistant. Use it after you add, rename or remove a setting, or to see how a
change looks in Home Assistant.

```bash
scripts/ha_screenshots/run.sh               # replace the pictures in the docs
scripts/ha_screenshots/run.sh /tmp/pictures # or put them in another folder
HA_VERSION=2026.12.0 scripts/ha_screenshots/run.sh /tmp/pictures
```

You need Docker, internet and about 9 GB of disk space for the images of ESPHome, Home
Assistant and Playwright. After they are downloaded, a run takes about a minute. Tested
on Linux only.

Look at the pictures before you commit them. The color window shows how long ago the
light changed, so that picture is different each time.

## How it works

1. `simulate.py` reads the full configuration of `airgradient-one.yaml`. It keeps the
   name, icon, unit, options and range of every entity, and replaces the hardware by an
   example value. ESPHome builds this as a normal Linux program.
2. `run.sh` starts that program and an empty Home Assistant on a separate Docker network
   without internet.
3. `shots.js` creates a user, adds the monitor, waits until every entity is there and
   takes the pictures in a browser.
4. `run.sh` removes the containers and the network. The build stays in
   `~/.cache/airgradient-ha-screenshots`; you can delete that folder when no run is
   busy.

A new switch, number, menu, button or text setting is picked up by itself. `simulate.py`
stops with a message for anything it cannot show correctly yet. A new sensor needs an
example value in `simulate.py`; the script tells you which one.

## Limits

- Only the AirGradient ONE.
- The settings do nothing: this shows what Home Assistant displays, not what the
  firmware does.
- **Firmware Update** has no icon here.
- The icon of **Left LED Notification Color** is there, but Home Assistant draws it in
  the color of the light: white on white by default.
- A newer Home Assistant can change its pages so that `shots.js` no longer finds a menu.
  It then saves what it saw as `failed.png` in the build folder.
