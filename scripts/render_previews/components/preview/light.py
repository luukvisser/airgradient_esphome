import esphome.codegen as cg
from esphome.components import light
import esphome.config_validation as cv
from esphome.const import CONF_OUTPUT_ID

Strip = cg.esphome_ns.namespace("preview").class_("Strip", light.AddressableLight)

CONFIG_SCHEMA = light.ADDRESSABLE_LIGHT_SCHEMA.extend(
    {cv.GenerateID(CONF_OUTPUT_ID): cv.declare_id(Strip)}
)


async def to_code(config):
    strip = cg.new_Pvariable(config[CONF_OUTPUT_ID])
    await light.register_light(strip, config)
    await cg.register_component(strip, config)
