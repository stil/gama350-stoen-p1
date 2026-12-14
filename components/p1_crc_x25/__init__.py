"""Checks P1 telegrams that carry a CRC-16/X-25 checksum.

Sits between the real UART and ESPHome's `dsmr` component. Telegrams with a
correct checksum are passed on with a standard DSMR checksum; others are
dropped. `dsmr` can then keep `crc_check: true`.
"""

import esphome.codegen as cg
from esphome.components import uart
import esphome.config_validation as cv
from esphome.const import CONF_ID

DEPENDENCIES = ["uart"]
MULTI_CONF = True

CONF_MAX_TELEGRAM_LENGTH = "max_telegram_length"

p1_crc_x25_ns = cg.esphome_ns.namespace("p1_crc_x25")
P1CrcX25 = p1_crc_x25_ns.class_(
    "P1CrcX25", uart.UARTComponent, cg.Component, uart.UARTDevice
)

CONFIG_SCHEMA = (
    cv.Schema(
        {
            cv.GenerateID(): cv.declare_id(P1CrcX25),
            cv.Optional(CONF_MAX_TELEGRAM_LENGTH, default=1700): cv.int_range(
                min=64, max=8192
            ),
        }
    )
    .extend(uart.UART_DEVICE_SCHEMA)
    .extend(cv.COMPONENT_SCHEMA)
)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID], config[CONF_MAX_TELEGRAM_LENGTH])
    await cg.register_component(var, config)
    await uart.register_uart_device(var, config)
