#!/usr/bin/env python3
"""Write the C++ lambdas under test, straight from packages/*.yaml, to a header.

Every entry must match exactly one lambda; a renamed or moved one is an error,
never a silently skipped test.

Usage: extract.py PACKAGES_DIR > lambdas.inc
"""

import sys
from pathlib import Path

import yaml

S8, PMS, PMST = "sensor_s8", "sensor_pms5003", "sensor_pms5003t"
SHT, GO, API = "sensor_sht40", "sensor_go_iaqs", "airgradient_api_esp32-c3"
F = "std::optional<float>"
AQI = "sensor_pm25_aqi"
SYNC = "co2_abc_write_period"

# name: (package, id of the nearest enclosing item, text only this lambda has, signature)
WANTED = {
    "s8_co2_filter": (S8, "co2", "co2_pressure_hpa", f"{F} %s(float x)"),
    "s8_cal_result": (
        S8,
        "co2_background_calibration",
        "reading the calibration result",
        "void %s()",
    ),
    "s8_sync_init": (S8, SYNC, "id(co2_abc_sync_attempt) = 0", "void %s()"),
    "s8_sync_again": (S8, SYNC, "id(co2_abc_sync_attempt) <", "bool %s()"),
    "s8_sync_step": (S8, SYNC, "auto transact", "void %s(int hours)"),
    "s8_sync_failed": (S8, SYNC, "return !id(co2_abc_sync_ok);", "bool %s()"),
    "s8_hours_select": (S8, SYNC, "atoi(x.", "int %s(std::string x)"),
    "s8_hours_switch": (S8, SYNC, "current_option()", "int %s()"),
    "pms_pm25": (PMS, "pm_2_5", "EPA Formula", f"{F} %s()"),
    "pms_preset": (PMS, "pm_2_5_batch_preset", "float s =", "void %s(std::string x)"),
    "pmst_pm25": (PMST, "pm_2_5", "EPA Formula", f"{F} %s()"),
    "pmst_preset": (PMST, "pm_2_5_batch_preset", "float s =", "void %s(std::string x)"),
    "pm_aqi": (AQI, "pm_2_5_aqi", "Hazardous", f"{F} %s()"),
    "pmst_temp": (PMST, "temp", "temp_scale", f"{F} %s(float x)"),
    "pmst_humidity": (PMST, "humidity", "humidity_scale", f"{F} %s(float x)"),
    "sht_temp": (SHT, "temp", "temp_scale", f"{F} %s(float x)"),
    "sht_humidity": (SHT, "humidity", "humidity_scale", f"{F} %s(float x)"),
    "go_score": (GO, "go_iaqs_score", "co2_score", f"{F} %s()"),
    "go_summary": (GO, "go_iaqs_score", "Unhealthy", "void %s(float x)"),
    "api_body": (API, "ag_payload", "freeHeap", "std::string %s()"),
    "api_boot_body": (API, None, "-50,", "std::string %s()"),
}
# Limits and options a user can set; the fuzzer stays inside them.
RANGES = [
    (S8, "co2_pressure_hpa"),
    (PMS, "pm_2_5_scaling_factor"),
    (PMS, "pm_2_5_intercept"),
    (PMST, "pm_2_5_scaling_factor"),
    (PMST, "pm_2_5_intercept"),
    (PMST, "temp_scale"),
    (PMST, "temp_offset"),
    (PMST, "humidity_scale"),
    (PMST, "humidity_offset"),
    (SHT, "temp_scale"),
    (SHT, "temp_offset"),
    (SHT, "humidity_scale"),
    (SHT, "humidity_offset"),
]
OPTIONS = [
    (S8, "co2_abc_interval_select"),
    (PMS, "pm_2_5_batch_preset"),
    (PMST, "pm_2_5_batch_preset"),
]
# Sensors whose lambda must give the published value: nothing may change it afterwards.
LAST = [
    (PMS, "pm_2_5"),
    (PMST, "pm_2_5"),
    (AQI, "pm_2_5_aqi"),
    (PMST, "temp"),
    (PMST, "humidity"),
    (SHT, "temp"),
    (SHT, "humidity"),
    (GO, "go_iaqs_score"),
]


# Inputs of the tested lambdas: averaging is expected, anything else would change the value.
INPUTS = [(pkg, i) for pkg in (PMS, PMST) for i in ("pm_0_3um", "pm_2_5_raw")]
INPUTS += [(pkg, i) for pkg in (PMST, SHT) for i in ("humidity_raw", "temp_raw")]
# Settings that must survive a restart (the air pressure is sent again by Home Assistant).
SAVED = [r for r in RANGES if r != (S8, "co2_pressure_hpa")] + OPTIONS


class Lambda(str):
    """A scalar tagged !lambda."""


class Loader(yaml.SafeLoader):
    """SafeLoader that keeps ESPHome's own tags as plain text."""


Loader.add_constructor("!lambda", lambda ld, n: Lambda(ld.construct_scalar(n)))
Loader.add_multi_constructor("!", lambda ld, _tag, n: str(n.value))


def walk(node, near=None):
    """Yield (nearest id, lambda text) and (id, dict) for every item."""
    if isinstance(node, dict):
        near = node.get("id", near)
        if "id" in node:
            yield near, node
        for key, value in node.items():
            if isinstance(value, Lambda) or (
                key == "lambda" and isinstance(value, str)
            ):
                yield near, str(value)
            else:
                yield from walk(value, near)
    elif isinstance(node, list):
        for value in node:
            yield from walk(value, near)


def only(found, what):
    if len(found) != 1:
        sys.exit(f"extract.py: expected exactly one {what}, found {len(found)}")
    return found[0]


def main():
    root = Path(sys.argv[1])
    items = {}
    for pkg in {w[0] for w in WANTED.values()}:
        with open(root / f"{pkg}.yaml", encoding="utf-8") as handle:
            items[pkg] = list(walk(yaml.load(handle, Loader)))

    def entity(pkg, ident, key):
        return only(
            [
                v
                for i, v in items[pkg]
                if i == ident and isinstance(v, dict) and key in v
            ],
            f"{pkg}.yaml item {ident} with {key}",
        )

    for name, (pkg, ident, text, signature) in WANTED.items():
        body = only(
            [
                v
                for i, v in items[pkg]
                if isinstance(v, str) and text in v and (ident is None or i == ident)
            ],
            f"lambda for {name} in {pkg}.yaml",
        )
        if "$" in body:
            sys.exit(f"extract.py: {name} uses a substitution, which is not supported")
        print(f'#line 1 "{pkg}.yaml:{name}"\n{signature % name} {{\n{body}\n}}')
    for pkg, ident in LAST:
        item = entity(pkg, ident, "id")
        filters = item.get("filters", [])
        if len(filters) != (0 if "lambda" in item else 1):
            sys.exit(f"extract.py: {pkg}.yaml {ident} has a filter that is not tested")
    for pkg in (PMS, PMST):
        if entity(pkg, "pm_2_5", "id").get("on_value") != [
            {"component.update": "pm_2_5_aqi"}
        ]:
            sys.exit(f"extract.py: {pkg}.yaml pm_2_5 does not update the AQI")
    for pkg, ident in INPUTS:
        for item in entity(pkg, ident, "id").get("filters", []):
            if set(item) != {"throttle_average"}:
                sys.exit(
                    f"extract.py: {pkg}.yaml {ident} has a filter that is not tested"
                )
    for pkg, ident in SAVED:
        if entity(pkg, ident, "restore_value")["restore_value"] is not True:
            sys.exit(f"extract.py: {pkg}.yaml {ident} is not restored after a restart")
    print('#line 1 "limits"')
    for pkg, ident in RANGES:
        item = entity(pkg, ident, "min_value")
        print(
            f"const Range {pkg}_{ident}{{{float(item['min_value'])}f, "
            f"{float(item['max_value'])}f, {float(item['initial_value'])}f}};"
        )
    for pkg, ident in OPTIONS:
        item = entity(pkg, ident, "options")
        options = ", ".join(f'"{o}"' for o in item["options"])
        print(f"const std::vector<std::string> {pkg}_{ident}{{{options}}};")
        print(f'const std::string {pkg}_{ident}_default{{"{item["initial_option"]}"}};')


main()
