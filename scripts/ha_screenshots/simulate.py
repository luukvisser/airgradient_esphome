"""Turn a resolved monitor config into one for ESPHome's host platform.

Every entity keeps its name, icon, unit, category, options and range. The hardware
behind it is replaced by a template with an example value.

Usage: simulate.py RESOLVED.yaml OUTPUT.yaml ESPHOME_VERSION
Prints how many entities are enabled by default.
"""

import json
import sys

import yaml

if len(sys.argv) != 4:
    sys.exit(__doc__)

COPY = (
    "name icon entity_category disabled_by_default unit_of_measurement device_class "
    "state_class accuracy_decimals options min_value max_value step min_length max_length "
    "pattern"
).split()

# The readings are those of scripts/render_previews.
VALUES = {
    "Carbon Dioxide": 1050,
    "PM2.5": 6.4,
    "PM2.5 AQI": 36,
    "PM2.5 Raw": 9,
    "PM1.0": 5,
    "PM10.0": 10,
    "PM0.3": 1020,
    "Temperature": 21.4,
    "Temperature Raw": 22.6,
    "Humidity": 48,
    "Humidity Raw": 45.1,
    "VOC index": 130,
    "NOx index": 1,
    "GO IAQS Score": 6,
    "GO IAQS Summary": "Moderate",
    "WiFi Signal": -55,
    "Wi-Fi Power Save (actual)": "off (full power)",
    "Uptime": 26,
    "Total Uptime": 410,
    "Boot Count": 6,
    "ESP Free Memory": 48,
    "ESP Temperature": 41,
    "ESPHome Version": sys.argv[3],
    "SenseAir S8 CO2 ABC Period (Sensor)": "14 days",
    "SenseAir S8 CO2 Calibration Result": "OK",
}
# Parts of a configuration with a name that is not the name of an entity.
NOT_ENTITIES = {"esphome", "substitutions", "web_server"}
# Parts with names that are not entities.
NOT_NESTED = {"effects", "filters", "parameters", "then", "variables"}
# Home Assistant shows these, but the simulation would lose them.
REFUSED = ("device_id", "assumed_state", "initial_state", "effects")
TEMPLATES = ("sensor", "text_sensor", "switch", "number", "select", "button", "text")


class Loader(yaml.SafeLoader):
    """Reads ESPHome's own tags, such as !lambda, as plain values."""


def plain(loader, _suffix, node):
    if isinstance(node, yaml.ScalarNode):
        return loader.construct_scalar(node)
    if isinstance(node, yaml.SequenceNode):
        return loader.construct_sequence(node, True)
    return loader.construct_mapping(node, True)


Loader.add_multi_constructor("!", plain)


def entities(node):
    """All entities Home Assistant sees, also those nested in a sensor platform."""
    if isinstance(node, dict):
        if "name" in node and not node.get("internal"):
            if not node["name"]:
                sys.exit("Cannot simulate an entity without a name yet")
            yield node
        node = [
            value
            for key, value in node.items()
            if key not in NOT_NESTED
            and not str(key).endswith("_action")
            # Skips automations, but not an entity such as on_latency of a radar sensor.
            and (
                not str(key).startswith("on_")
                or (isinstance(value, dict) and "name" in value)
            )
        ]
    if isinstance(node, list):
        for value in node:
            yield from entities(value)


def first_state(entity):
    """The state after the first start, when there is nothing to restore yet."""
    mode = entity.get("restore_mode", "ALWAYS_OFF")
    return mode.replace("RESTORE_DEFAULT", "ALWAYS")


def check(domain, entity):
    """Stop if the picture would differ from the real monitor."""
    lost = [key for key in REFUSED if entity.get(key)]
    if domain in ("switch", "number", "select", "text") and "lambda" in entity:
        lost.append("lambda")
    if lost:
        sys.exit(f"Cannot simulate '{lost[0]}' of '{entity['name']}' yet")


def template(domain, number, entity, publish):
    new = {"platform": "template", "id": f"sim_{domain}_{number}"}
    new |= {key: entity[key] for key in COPY if key in entity}
    if domain in ("number", "text") and "mode" in entity:
        new["mode"] = entity["mode"]
    if domain in ("sensor", "text_sensor"):
        if entity["name"] not in VALUES:
            sys.exit(f"Add an example value for '{entity['name']}' to {sys.argv[0]}")
        value = json.dumps(VALUES[entity["name"]])
        publish.append(f"id({new['id']}).publish_state({value});")
        new["update_interval"] = "never"
    elif domain == "button":
        new["on_press"] = []
    else:
        new["optimistic"] = True
        for key in ("initial_value", "initial_option"):
            if key in entity:
                new[key] = entity[key]
        if domain == "switch":
            new["restore_mode"] = first_state(entity)
        if domain == "text" and not entity.get("initial_value"):
            publish.append(f'id({new["id"]}).publish_state("");')
    return new


def main():
    with open(sys.argv[1], encoding="utf-8") as file:
        config = yaml.load(file, Loader)
    for domain in config.keys() - NOT_ENTITIES - {*TEMPLATES, "light", "update"}:
        for entity in entities(config[domain]):
            sys.exit(f"Cannot simulate the {domain} '{entity['name']}' yet")
    for entity in entities(config.get("light")):
        if entity["platform"] != "rgb":
            sys.exit(f"Cannot simulate the {entity['platform']} light yet")

    for domain in (*TEMPLATES, "light", "update"):
        for entity in entities(config.get(domain)):
            check(domain, entity)

    publish = []
    out = {
        "esphome": {
            "name": config["esphome"]["name"],
            "friendly_name": config["esphome"]["friendly_name"],
            "project": config["esphome"]["project"],
        },
        "host": {"mac_address": "02:00:00:00:00:01"},
        "logger": {},
        "api": {},
        "external_components": [{"source": "components"}],
    }
    for domain in TEMPLATES:
        found = [
            template(domain, number, entity, publish)
            for number, entity in enumerate(entities(config.get(domain)))
        ]
        if found:
            out[domain] = found
    out["output"] = [
        {"platform": "template", "id": f"out_{c}", "type": "float", "write_action": []}
        for c in ("red", "green", "blue")
    ]
    out["light"] = [
        {key: entity[key] for key in COPY if key in entity}
        | {"platform": "rgb", "id": f"sim_light_{i}"}
        | {"restore_mode": first_state(entity)}
        | {c: f"out_{c}" for c in ("red", "green", "blue")}
        for i, entity in enumerate(entities(config.get("light")))
    ]
    out["update"] = [
        {key: entity[key] for key in COPY if key in entity} | {"platform": "sim"}
        for entity in entities(config.get("update"))
    ]
    out["esphome"]["on_boot"] = {
        "priority": -200,
        "then": [{"lambda": "\n".join(publish)}],
    }
    with open(sys.argv[2], "w", encoding="utf-8") as file:
        yaml.safe_dump(out, file, sort_keys=False, allow_unicode=True, width=1000)

    active = [
        entity["name"]
        for domain in (*TEMPLATES, "light", "update")
        for entity in entities(config.get(domain))
        if not entity.get("disabled_by_default")
    ]
    print(len(active))


main()
