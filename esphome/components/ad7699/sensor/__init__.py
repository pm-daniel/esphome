import esphome.codegen as cg
from esphome.components import sensor, voltage_sampler
import esphome.config_validation as cv
from esphome.const import (
    CONF_CHANNEL,
    CONF_TYPE,
    DEVICE_CLASS_TEMPERATURE,
    DEVICE_CLASS_VOLTAGE,
    STATE_CLASS_MEASUREMENT,
    UNIT_CELSIUS,
    UNIT_VOLT,
)

from .. import AD7699, CONF_AD7699_ID, ad7699_ns

AUTO_LOAD = ["voltage_sampler"]
DEPENDENCIES = ["ad7699"]

CONF_INPUT_CONFIG = "input_config"

AD7699Multiplexer = ad7699_ns.enum("AD7699Multiplexer")
CHANNEL_OPTIONS = {
    "IN0": AD7699Multiplexer.AD7699_MULTIPLEXER_IN0,
    "IN1": AD7699Multiplexer.AD7699_MULTIPLEXER_IN1,
    "IN2": AD7699Multiplexer.AD7699_MULTIPLEXER_IN2,
    "IN3": AD7699Multiplexer.AD7699_MULTIPLEXER_IN3,
    "IN4": AD7699Multiplexer.AD7699_MULTIPLEXER_IN4,
    "IN5": AD7699Multiplexer.AD7699_MULTIPLEXER_IN5,
    "IN6": AD7699Multiplexer.AD7699_MULTIPLEXER_IN6,
    "IN7": AD7699Multiplexer.AD7699_MULTIPLEXER_IN7,
}

AD7699InputConfig = ad7699_ns.enum("AD7699InputConfig")
INPUT_CONFIG_OPTIONS = {
    "BIPOLAR_DIFFERENTIAL": AD7699InputConfig.AD7699_INCC_BIPOLAR_DIFF_PAIRS,
    "BIPOLAR_COM": AD7699InputConfig.AD7699_INCC_BIPOLAR_COM,
    "UNIPOLAR_DIFFERENTIAL": AD7699InputConfig.AD7699_INCC_UNIPOLAR_DIFF_PAIRS,
    "UNIPOLAR_COM_GND": AD7699InputConfig.AD7699_INCC_UNIPOLAR_COM_GND,
    "UNIPOLAR_GND": AD7699InputConfig.AD7699_INCC_UNIPOLAR_GND,
}

AD7699Sensor = ad7699_ns.class_(
    "AD7699Sensor",
    cg.PollingComponent,
    sensor.Sensor,
    voltage_sampler.VoltageSampler,
    cg.Parented.template(AD7699),
)

TYPE_ADC = "adc"
TYPE_TEMPERATURE = "temperature"

CONFIG_SCHEMA = cv.typed_schema(
    {
        TYPE_ADC: sensor.sensor_schema(
            AD7699Sensor,
            unit_of_measurement=UNIT_VOLT,
            accuracy_decimals=6,
            device_class=DEVICE_CLASS_VOLTAGE,
            state_class=STATE_CLASS_MEASUREMENT,
        )
        .extend(
            {
                cv.GenerateID(CONF_AD7699_ID): cv.use_id(AD7699),
                cv.Required(CONF_CHANNEL): cv.enum(CHANNEL_OPTIONS, upper=True),
                cv.Optional(CONF_INPUT_CONFIG, default="UNIPOLAR_GND"): cv.enum(
                    INPUT_CONFIG_OPTIONS, upper=True, space="_"
                ),
            }
        )
        .extend(cv.polling_component_schema("60s")),
        TYPE_TEMPERATURE: sensor.sensor_schema(
            AD7699Sensor,
            unit_of_measurement=UNIT_CELSIUS,
            accuracy_decimals=2,
            device_class=DEVICE_CLASS_TEMPERATURE,
            state_class=STATE_CLASS_MEASUREMENT,
        )
        .extend(
            {
                cv.GenerateID(CONF_AD7699_ID): cv.use_id(AD7699),
            }
        )
        .extend(cv.polling_component_schema("60s")),
    },
    default_type=TYPE_ADC,
)


async def to_code(config):
    var = await sensor.new_sensor(config)
    await cg.register_component(var, config)
    await cg.register_parented(var, config[CONF_AD7699_ID])

    if config[CONF_TYPE] == TYPE_ADC:
        cg.add(var.set_channel(config[CONF_CHANNEL]))
        cg.add(var.set_input_config(config[CONF_INPUT_CONFIG]))
    elif config[CONF_TYPE] == TYPE_TEMPERATURE:
        cg.add(var.set_temperature_mode(True))
