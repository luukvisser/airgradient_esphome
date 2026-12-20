# Host tests

Runs the C++ lambdas of the sensor packages on a computer, without a device: the S8 sync
and calibration replies, CO2 compensation, PM2.5 correction, the Open Air's AQI (the ONE
uses ESPHome's own `aqi` component, which is not tested), temperature and humidity, the
GO IAQS score and the upload body.

```bash
tests/host/run.sh [seed] [rounds]   # default 1 and 200000
tests/host/selftest.sh              # checks that run.sh notices mistakes
```

`extract.py` takes the lambdas from `packages/*.yaml` on every run, so the tests always
use the current code. It stops when a lambda is renamed or moved, when a filter is added
before or after a tested PM2.5 or humidity lambda or after a temperature, AQI or score
lambda, or when a PM2.5, temperature, humidity or CO2 ABC interval setting is no longer
restored after a restart. `stubs.h` replaces the ESPHome objects, and `harness.cpp`
feeds random and edge values and checks properties. The same seed gives the same run.
Below 1000 rounds not every check may get its turn; the output then says how many did.

Exit code: 0 all checks pass, 1 a check failed, 2 anything else: wrong arguments, the
sandbox or the build did not work, a sanitizer error, or the 600 s limit.

Needs Linux with `g++` 12 or newer (tested with 14.2), `bubblewrap` and `python3-yaml`.
The code is built and run without network and with the repository read-only. CI does not
run these tests.

Not covered: default values and steps of the settings, which sensor output feeds which
id, timing, Wi-Fi, real sensors, ESPHome itself, filters after the CO2 lambda, the LED
and display code, and the VOC/NOx package. The stubs are written from ESPHome 2026.11.1.
