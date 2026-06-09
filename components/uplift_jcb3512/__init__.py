"""ESPHome external component for Uplift V2 / Jiecang JCB3512-100 controllers.

The controller does not accept UART commands. We read height telemetry on its
DTX line (4-byte frames `[01 01 HI LO]`, height in 0.1 inch units), and emulate
the OEM handset by pulling HS0/HS1 to GND like physical buttons.
"""
import esphome.codegen as cg
import esphome.config_validation as cv
from esphome import pins
from esphome.components import sensor, uart
from esphome.const import CONF_ID

DEPENDENCIES = ["uart"]
AUTO_LOAD = ["sensor"]

uplift_ns = cg.esphome_ns.namespace("uplift_jcb3512")
UpliftJcb3512 = uplift_ns.class_(
    "UpliftJcb3512", cg.Component, uart.UARTDevice
)

CONF_UP_PIN = "up_pin"
CONF_DOWN_PIN = "down_pin"
CONF_HEIGHT_SENSOR = "height"
CONF_STOPPING_DISTANCE = "stopping_distance"
CONF_HEIGHT_MIN = "height_min"
CONF_HEIGHT_MAX = "height_max"

CONFIG_SCHEMA = (
    cv.Schema(
        {
            cv.GenerateID(): cv.declare_id(UpliftJcb3512),
            cv.Required(CONF_UP_PIN): pins.internal_gpio_output_pin_schema,
            cv.Required(CONF_DOWN_PIN): pins.internal_gpio_output_pin_schema,
            cv.Optional(CONF_HEIGHT_SENSOR): sensor.sensor_schema(
                unit_of_measurement="in",
                accuracy_decimals=1,
                icon="mdi:human-male-height-variant",
            ),
            cv.Optional(CONF_STOPPING_DISTANCE, default=0.7): cv.float_range(
                min=0.0, max=5.0
            ),
            cv.Optional(CONF_HEIGHT_MIN, default=24.0): cv.float_,
            cv.Optional(CONF_HEIGHT_MAX, default=50.0): cv.float_,
        }
    )
    .extend(cv.COMPONENT_SCHEMA)
    .extend(uart.UART_DEVICE_SCHEMA)
)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    await uart.register_uart_device(var, config)

    up_pin = await cg.gpio_pin_expression(config[CONF_UP_PIN])
    cg.add(var.set_up_pin(up_pin))
    down_pin = await cg.gpio_pin_expression(config[CONF_DOWN_PIN])
    cg.add(var.set_down_pin(down_pin))

    if CONF_HEIGHT_SENSOR in config:
        sens = await sensor.new_sensor(config[CONF_HEIGHT_SENSOR])
        cg.add(var.set_height_sensor(sens))

    cg.add(var.set_stopping_distance(config[CONF_STOPPING_DISTANCE]))
    cg.add(var.set_height_min(config[CONF_HEIGHT_MIN]))
    cg.add(var.set_height_max(config[CONF_HEIGHT_MAX]))
