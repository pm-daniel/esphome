import esphome.codegen as cg
from esphome.components import spi
import esphome.config_validation as cv
from esphome.const import CONF_ID

CODEOWNERS = ["@yourusername"]
DEPENDENCIES = ["spi"]
MULTI_CONF = True

CONF_AD7699_ID = "ad7699_id"

ad7699_ns = cg.esphome_ns.namespace("ad7699")
AD7699 = ad7699_ns.class_("AD7699", cg.Component, spi.SPIDevice)

AD7699Bandwidth = ad7699_ns.enum("AD7699Bandwidth")
BANDWIDTH_OPTIONS = {
    "FULL": AD7699Bandwidth.AD7699_BW_FULL,
    "QUARTER": AD7699Bandwidth.AD7699_BW_QUARTER,
}

AD7699Reference = ad7699_ns.enum("AD7699Reference")
REFERENCE_OPTIONS = {
    "INTERNAL": AD7699Reference.AD7699_REF_INTERNAL_TEMP_ON,
    "EXTERNAL": AD7699Reference.AD7699_REF_EXTERNAL,
    "EXTERNAL_BUFFERED": AD7699Reference.AD7699_REF_EXTERNAL_BUFFERED,
    "EXTERNAL_TEMP": AD7699Reference.AD7699_REF_EXTERNAL_TEMP_ON,
    "EXTERNAL_BUFFERED_TEMP": AD7699Reference.AD7699_REF_EXTERNAL_BUF_TEMP_ON,
}

CONFIG_SCHEMA = (
    cv.Schema(
        {
            cv.GenerateID(): cv.declare_id(AD7699),
            cv.Optional("reference_voltage", default=5.0): cv.float_range(
                min=0.5, max=5.5
            ),
            cv.Optional("bandwidth", default="FULL"): cv.enum(
                BANDWIDTH_OPTIONS, upper=True
            ),
            cv.Optional("reference_mode", default="EXTERNAL"): cv.enum(
                REFERENCE_OPTIONS, upper=True, space="_"
            ),
            cv.Optional("config_readback", default=True): cv.boolean,
        }
    )
    .extend(cv.COMPONENT_SCHEMA)
    .extend(spi.spi_device_schema(cs_pin_required=True))
)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    await spi.register_spi_device(var, config)

    cg.add(var.set_reference_voltage(config["reference_voltage"]))
    cg.add(var.set_bandwidth(config["bandwidth"]))
    cg.add(var.set_reference(config["reference_mode"]))
    cg.add(var.set_config_readback(config["config_readback"]))
