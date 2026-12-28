# SPDX-License-Identifier: GPL-2.0-or-later
"""Decoder for the Vevor 7-in-1 weather station in ESPHome, ported from rtl_433."""

import esphome.codegen as cg
from esphome.components import binary_sensor, cc1101, sensor
import esphome.config_validation as cv
from esphome.const import (
    CONF_ID,
    DEVICE_CLASS_BATTERY,
    DEVICE_CLASS_HUMIDITY,
    DEVICE_CLASS_ILLUMINANCE,
    DEVICE_CLASS_PRECIPITATION,
    DEVICE_CLASS_SIGNAL_STRENGTH,
    DEVICE_CLASS_TEMPERATURE,
    DEVICE_CLASS_WIND_SPEED,
    ENTITY_CATEGORY_DIAGNOSTIC,
    STATE_CLASS_MEASUREMENT,
    STATE_CLASS_TOTAL_INCREASING,
    UNIT_CELSIUS,
    UNIT_DECIBEL_MILLIWATT,
    UNIT_DEGREES,
    UNIT_LUX,
    UNIT_MILLIMETER,
    UNIT_PERCENT,
)

CODEOWNERS = ["@MakerRZ"]
DEPENDENCIES = ["cc1101"]
AUTO_LOAD = ["sensor", "binary_sensor"]

vevor7in1_ns = cg.esphome_ns.namespace("vevor7in1_decoder")
Vevor7in1Decoder = vevor7in1_ns.class_("Vevor7in1Decoder", cg.Component)

CONF_CC1101_ID = "cc1101_id"
CONF_STATION_ID = "station_id"
CONF_RAIN_FILTER = "rain_filter"
CONF_ILLUMINANCE_FILTER = "illuminance_filter"
CONF_BATTERY_LOW = "battery_low"


def _measurement(unit, decimals, **kwargs):
    if unit is not None:
        kwargs["unit_of_measurement"] = unit
    return sensor.sensor_schema(
        accuracy_decimals=decimals, state_class=STATE_CLASS_MEASUREMENT, **kwargs
    )


SENSORS = {
    "temperature": _measurement(
        UNIT_CELSIUS, 1, device_class=DEVICE_CLASS_TEMPERATURE
    ),
    "humidity": _measurement(UNIT_PERCENT, 0, device_class=DEVICE_CLASS_HUMIDITY),
    "rain": sensor.sensor_schema(
        unit_of_measurement=UNIT_MILLIMETER,
        accuracy_decimals=1,
        device_class=DEVICE_CLASS_PRECIPITATION,
        state_class=STATE_CLASS_TOTAL_INCREASING,
    ),
    "wind_speed": _measurement("km/h", 1, device_class=DEVICE_CLASS_WIND_SPEED),
    "wind_gust": _measurement("km/h", 1, device_class=DEVICE_CLASS_WIND_SPEED),
    "wind_direction": _measurement(UNIT_DEGREES, 0, icon="mdi:compass-outline"),
    "uv_index": _measurement(None, 0, icon="mdi:sun-wireless"),
    "illuminance": _measurement(UNIT_LUX, 0, device_class=DEVICE_CLASS_ILLUMINANCE),
    "rssi": _measurement(
        UNIT_DECIBEL_MILLIWATT,
        1,
        device_class=DEVICE_CLASS_SIGNAL_STRENGTH,
        entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
    ),
    "frequency_offset": _measurement(
        "kHz", 1, icon="mdi:sine-wave", entity_category=ENTITY_CATEGORY_DIAGNOSTIC
    ),
    "link_quality": _measurement(
        None, 0, icon="mdi:signal", entity_category=ENTITY_CATEGORY_DIAGNOSTIC
    ),
}

CONFIG_SCHEMA = cv.All(
    cv.Schema(
        {
            cv.GenerateID(): cv.declare_id(Vevor7in1Decoder),
            cv.GenerateID(CONF_CC1101_ID): cv.use_id(cc1101.CC1101Component),
            cv.Optional(CONF_STATION_ID, default=0): cv.hex_uint16_t,
            cv.Optional(CONF_RAIN_FILTER, default=True): cv.boolean,
            cv.Optional(CONF_ILLUMINANCE_FILTER, default=True): cv.boolean,
            cv.Optional(CONF_BATTERY_LOW): binary_sensor.binary_sensor_schema(
                device_class=DEVICE_CLASS_BATTERY,
            ),
            **{cv.Optional(key): schema for key, schema in SENSORS.items()},
        }
    ).extend(cv.COMPONENT_SCHEMA),
    cv.require_esphome_version(2026, 2, 0),
)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)

    radio = await cg.get_variable(config[CONF_CC1101_ID])
    cg.add(radio.register_listener(var))

    cg.add(var.set_station_id(config[CONF_STATION_ID]))
    cg.add(var.set_rain_filter(config[CONF_RAIN_FILTER]))
    cg.add(var.set_illuminance_filter(config[CONF_ILLUMINANCE_FILTER]))

    for key in SENSORS:
        if key in config:
            sens = await sensor.new_sensor(config[key])
            cg.add(getattr(var, f"set_{key}_sensor")(sens))
    if CONF_BATTERY_LOW in config:
        sens = await binary_sensor.new_binary_sensor(config[CONF_BATTERY_LOW])
        cg.add(var.set_battery_low_binary_sensor(sens))
