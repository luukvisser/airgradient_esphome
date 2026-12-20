import esphome.codegen as cg
from esphome.components import display
import esphome.config_validation as cv
from esphome.const import CONF_ID, CONF_LAMBDA, CONF_PAGES

Oled = cg.esphome_ns.namespace("preview").class_("Oled", display.DisplayBuffer)

CONFIG_SCHEMA = cv.All(
    display.FULL_DISPLAY_SCHEMA.extend({cv.GenerateID(): cv.declare_id(Oled)}),
    cv.has_at_most_one_key(CONF_PAGES, CONF_LAMBDA),
)


async def to_code(config):
    await display.register_display(cg.new_Pvariable(config[CONF_ID]), config)
