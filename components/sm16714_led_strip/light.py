import esphome.codegen as cg
import esphome.config_validation as cv
from esphome import pins
from esphome.components import light
from esphome.const import (
    CONF_CHANNEL,
    CONF_NUM_LEDS,
    CONF_OUTPUT_ID,
    CONF_PIN,
)

CODEOWNERS = ["@yourusername"]
DEPENDENCIES = ["esp32"]

sm16714_ns = cg.esphome_ns.namespace("sm16714_led_strip")
SM16714LightOutput = sm16714_ns.class_(
    "SM16714LightOutput", light.AddressableLight
)

# SM16714 specific config
CONF_CURRENT_RED = "current_red"
CONF_CURRENT_GREEN = "current_green"
CONF_CURRENT_BLUE = "current_blue"
CONF_CURRENT_WHITE = "current_white"
CONF_MAX_REFRESH_RATE = "max_refresh_rate"

CONFIG_SCHEMA = cv.All(
    light.ADDRESSABLE_LIGHT_SCHEMA.extend(
        {
            cv.GenerateID(CONF_OUTPUT_ID): cv.declare_id(SM16714LightOutput),
            cv.Required(CONF_PIN): pins.internal_gpio_output_pin_number,
            cv.Required(CONF_NUM_LEDS): cv.positive_not_null_int,
            cv.Optional(CONF_MAX_REFRESH_RATE): cv.positive_time_period_microseconds,
            cv.Optional(CONF_CURRENT_RED, default=31): cv.int_range(min=0, max=31),
            cv.Optional(CONF_CURRENT_GREEN, default=31): cv.int_range(min=0, max=31),
            cv.Optional(CONF_CURRENT_BLUE, default=31): cv.int_range(min=0, max=31),
            cv.Optional(CONF_CURRENT_WHITE, default=31): cv.int_range(min=0, max=31),
        }
    ),
)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_OUTPUT_ID])
    await light.register_light(var, config)
    await cg.register_component(var, config)

    cg.add(var.set_num_leds(config[CONF_NUM_LEDS]))
    cg.add(var.set_pin(config[CONF_PIN]))

    if CONF_MAX_REFRESH_RATE in config:
        cg.add(var.set_max_refresh_rate(config[CONF_MAX_REFRESH_RATE]))

    cg.add(
        var.set_current_control(
            config[CONF_CURRENT_RED],
            config[CONF_CURRENT_GREEN],
            config[CONF_CURRENT_BLUE],
            config[CONF_CURRENT_WHITE],
        )
    )
