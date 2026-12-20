# Render the display and LEDs without a monitor

Draws every display page and LED mode on your computer, with the same YAML and C++ from
`packages/` that runs on a monitor. Use it to:

- see the effect of a change to the display or LEDs without flashing a monitor;
- redraw the images in the docs after such a change.

You need Docker, and internet for the first run (it downloads the ESPHome image and the
font). Tested on Linux only.

## While developing

```bash
scripts/render_previews/run.sh /tmp/preview
```

Open `/tmp/preview/overview.png` for all pages and modes in one picture; the `display/`
and `led/` folders have them one by one. Set readings to see how they look:

```bash
CO2=1400 PM25=112.3 TEMP=-5 scripts/render_previews/run.sh /tmp/preview
CO2=nan scripts/render_previews/run.sh /tmp/preview   # no reading yet
```

You can set `CO2`, `PM25`, `TEMP`, `HUMIDITY`, `VOC` and `NOX` to a plain number such as
`6.4`, or to `nan` (no reading), and `LED_BRIGHTNESS` and `LED_FADE` to 0–100.

Two runs at once wait for each other. Once it is a run's turn, it first removes
`overview.png`, `display/*.png` and `led/*.png` from the folder you name, so a failed
build leaves no old images. A run that stops earlier (a refused reading, or Docker is
not running) leaves the folder as it was.

The first run builds everything (about 30 seconds, plus the download of the ESPHome
image). After that, other readings take about 10 seconds and a changed package about 11.
The build is kept in `~/.cache/airgradient-render`; you can delete that folder when no
run is busy.

## Redraw the docs images

```bash
scripts/render_previews/run.sh
```

This always uses the same example readings, so an image only changes when the code does.
Look at the changed images before you commit them.

## How it works

1. `render.yaml` loads the display, LED, AQI and GO IAQS packages and builds them for
   ESPHome's `host` platform, which makes a normal Linux program.
2. `components/preview/` replaces the two hardware parts: the OLED and the LED strip
   become blocks of memory. It also gives a fixed time for the clock page. ESPHome does
   all the drawing, with the real fonts.
3. The program selects every **Display Page** and **LED Mode** in turn, like a user
   would, and saves the pixels.
4. `draw.py` turns the pixels into PNG files.

A new page or mode is picked up by itself. The image of one that is gone is removed.
Update the tables in `docs/display.md` or `docs/led.md` yourself.

## Limits

- LED colors include ESPHome's gamma correction and the way a screen shows light. They
  are calculated, not compared with a photo: real LEDs look a little different. The glow
  and the lighter center of an LED are decoration, and the gray of an unlit LED is an
  assumed bit of room light.
- The five `co2-bar-*` images always show the same CO₂ levels, whatever you set.
- The boot page, the notification LED, sensors, Wi-Fi and timing on a real monitor are
  not covered.
