# Installing firmware

The easiest way to flash firmware is directly from the browser — no ESPHome or Python
installation required.

**The first install needs USB.** A monitor that still runs AirGradient's own firmware
cannot be switched over Wi-Fi: that firmware only fetches updates from AirGradient. Once
this firmware is on it, [updates go over Wi-Fi](#ota-updates).

1. Open
   **[luukvisser.github.io/airgradient_esphome](https://luukvisser.github.io/airgradient_esphome/)**
   in a Chromium-based browser (Chrome or Edge — Firefox does not support Web Serial).
2. The page lists all supported devices, each with a **Connect** button.

   ![GitHub Pages install page](images/esphome_flash.png)

3. Put the monitor in boot mode, as
   [AirGradient's guide](https://www.airgradient.com/documentation/firmwares/)
   describes:
   1. Hold the BOOT button with a paperclip through the pin hole: on the back of the
      ONE, on the underside of the Open Air.
   2. While you hold it, connect the monitor to your computer with a USB-C **data**
      cable. A cable that only charges does not work.
   3. Release the button. The screen and LEDs stay off, which is normal.
4. Click **Connect** next to your device.
5. The browser will prompt you to select a serial port — choose the one that corresponds
   to your device (typically listed as `USB JTAG / Serial Debug` or similar). If it is
   not in the list, try another cable and repeat step 3.
6. Follow the on-screen prompts. The installer asks whether to erase the device first:
   erase when coming from stock AirGradient (or other) firmware; skip it to keep Wi-Fi,
   the API key and settings when reinstalling this firmware.

> **Note:** The install page is only live after the first release has been published via
> the CI/CD pipeline. If the page returns a 404, no release has been tagged yet.

---

## Published URLs

After the first release, every device has the following URLs:

```
https://luukvisser.github.io/airgradient_esphome/                         # landing page
https://luukvisser.github.io/airgradient_esphome/<slug>/manifest.json     # update manifest
https://luukvisser.github.io/airgradient_esphome/<slug>/firmware/latest/  # latest binaries
https://luukvisser.github.io/airgradient_esphome/<slug>/firmware/<ver>/   # pinned version
```

`<slug>` is the device slug from [`devices.yaml`](../devices.yaml) — one of
`airgradient-one` or `airgradient-open-air`. Spelled out:

```
https://luukvisser.github.io/airgradient_esphome/airgradient-one/manifest.json
https://luukvisser.github.io/airgradient_esphome/airgradient-open-air/manifest.json
```

These are the same URLs the devices themselves poll (`update.http_request.source` in
each device YAML), so they always point at the newest published release for that device.

---

## OTA updates

Once flashed, the device **checks** for new firmware by itself, but only installs it
when you ask. Every 24 hours by default (set with the **Update Check Interval** select:
Off, 6 hours, 24 hours or weekly) it fetches its manifest and compares the available
version to the installed one. A newer version shows up on the **Firmware Update** entity
in Home Assistant. Install it from there, or double-click the config button (check +
install).

```mermaid
sequenceDiagram
    participant D as Device (every 24 h)
    participant P as GitHub Pages
    participant U as You (Home Assistant / config button)

    D->>P: GET /slug/manifest.json
    P-->>D: { version, ota_url, md5 }
    D->>D: Compare to installed version
    alt New version available
        D->>D: Show "update available"
        U->>D: Install
        D->>P: Download OTA binary
        D->>D: Verify MD5, flash, reboot
    end
```
