"""Birthdays: the ESPHome side. register_plugin() reads the id, version, tile memory and the screen's texts from the
manifest and translations/ beside this folder; the two settings are entities of plugin.yaml (docs/FIRMWARE_API.md)."""
import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import number, smart_display, switch
from esphome.const import CONF_ID

DEPENDENCIES = ["smart_display"]

CONF_POPUP = "popup"
CONF_POPUP_HOUR = "popup_hour"

birthdays_ns = cg.esphome_ns.namespace("birthdays")
Birthdays = birthdays_ns.class_("Birthdays", cg.Component)

CONFIG_SCHEMA = cv.Schema(
    {
        cv.GenerateID(): cv.declare_id(Birthdays),
        cv.Required(CONF_POPUP): cv.use_id(switch.Switch),
        cv.Required(CONF_POPUP_HOUR): cv.use_id(number.Number),
    }
).extend(cv.COMPONENT_SCHEMA)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    await smart_display.register_plugin(var, __file__)
    cg.add(var.set_popup(await cg.get_variable(config[CONF_POPUP])))
    cg.add(var.set_popup_hour(await cg.get_variable(config[CONF_POPUP_HOUR])))
