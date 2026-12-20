import esphome.codegen as cg
from esphome.components import update
import esphome.config_validation as cv

SimUpdate = cg.esphome_ns.namespace("sim").class_(
    "SimUpdate", update.UpdateEntity, cg.Component
)
CONFIG_SCHEMA = update.update_schema(SimUpdate).extend(cv.COMPONENT_SCHEMA)


async def to_code(config):
    var = await update.new_update(config)
    await cg.register_component(var, config)
