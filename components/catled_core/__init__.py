import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import light, binary_sensor, sensor, text_sensor
from esphome.const import CONF_ID, CONF_NAME

DEPENDENCIES = ["light", "binary_sensor", "sensor", "text_sensor"]
AUTO_LOAD = ["text_sensor"]

catled_core_ns = cg.esphome_ns.namespace("catled_core")
CatledCoreComponent = catled_core_ns.class_("CatledCoreComponent", cg.Component)

CONF_STRIP1 = "strip1"
CONF_STRIP2 = "strip2"
CONF_TOUCH1 = "touch1"
CONF_TOUCH2 = "touch2"
CONF_HALL1 = "hall1"
CONF_HALL2 = "hall2"
CONF_VOICE = "voice"

# 输出实体（本组件自行创建并发布）
CONF_SCENE = "scene"
CONF_PLAYING = "playing"
CONF_TARGET_BRI = "target_brightness"
CONF_SMOOTH_BRI = "smoothed_brightness"
CONF_WIFI_CLIENTS = "wifi_clients"
CONF_TOUCH1_COUNT = "touch1_count"
CONF_TOUCH2_COUNT = "touch2_count"
CONF_HALL1_COUNT = "hall1_count"
CONF_HALL2_COUNT = "hall2_count"
CONF_TOUCH1_AGE = "touch1_age"
CONF_TOUCH2_AGE = "touch2_age"
CONF_HALL1_AGE = "hall1_age"
CONF_HALL2_AGE = "hall2_age"

CONFIG_SCHEMA = cv.Schema({
    cv.GenerateID(): cv.declare_id(CatledCoreComponent),
    cv.Required(CONF_STRIP1): cv.use_id(light.LightState),
    cv.Required(CONF_STRIP2): cv.use_id(light.LightState),
    cv.Required(CONF_TOUCH1): cv.use_id(binary_sensor.BinarySensor),
    cv.Required(CONF_TOUCH2): cv.use_id(binary_sensor.BinarySensor),
    cv.Required(CONF_HALL1): cv.use_id(binary_sensor.BinarySensor),
    cv.Required(CONF_HALL2): cv.use_id(binary_sensor.BinarySensor),
    cv.Required(CONF_VOICE): cv.use_id(sensor.Sensor),

    cv.Required(CONF_SCENE): text_sensor.text_sensor_schema(),
    cv.Required(CONF_PLAYING): binary_sensor.binary_sensor_schema(),
    cv.Optional(CONF_TARGET_BRI): sensor.sensor_schema(accuracy_decimals=2),
    cv.Optional(CONF_SMOOTH_BRI): sensor.sensor_schema(accuracy_decimals=2),
    cv.Optional(CONF_WIFI_CLIENTS): sensor.sensor_schema(accuracy_decimals=0),
    cv.Optional(CONF_TOUCH1_COUNT): sensor.sensor_schema(accuracy_decimals=0),
    cv.Optional(CONF_TOUCH2_COUNT): sensor.sensor_schema(accuracy_decimals=0),
    cv.Optional(CONF_HALL1_COUNT): sensor.sensor_schema(accuracy_decimals=0),
    cv.Optional(CONF_HALL2_COUNT): sensor.sensor_schema(accuracy_decimals=0),
    cv.Optional(CONF_TOUCH1_AGE): sensor.sensor_schema(accuracy_decimals=0, unit_of_measurement="s"),
    cv.Optional(CONF_TOUCH2_AGE): sensor.sensor_schema(accuracy_decimals=0, unit_of_measurement="s"),
    cv.Optional(CONF_HALL1_AGE): sensor.sensor_schema(accuracy_decimals=0, unit_of_measurement="s"),
    cv.Optional(CONF_HALL2_AGE): sensor.sensor_schema(accuracy_decimals=0, unit_of_measurement="s"),
}).extend(cv.COMPONENT_SCHEMA)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)

    strip1 = await cg.get_variable(config[CONF_STRIP1])
    cg.add(var.set_strip1(strip1))
    strip2 = await cg.get_variable(config[CONF_STRIP2])
    cg.add(var.set_strip2(strip2))

    for key, setter in [
        (CONF_TOUCH1, var.set_touch1),
        (CONF_TOUCH2, var.set_touch2),
        (CONF_HALL1, var.set_hall1),
        (CONF_HALL2, var.set_hall2),
    ]:
        bs = await cg.get_variable(config[key])
        cg.add(setter(bs))

    voice = await cg.get_variable(config[CONF_VOICE])
    cg.add(var.set_voice(voice))

    scene = await text_sensor.new_text_sensor(config[CONF_SCENE])
    cg.add(var.set_out_scene(scene))
    playing = await binary_sensor.new_binary_sensor(config[CONF_PLAYING])
    cg.add(var.set_out_playing(playing))

    if CONF_TARGET_BRI in config:
        cg.add(var.set_out_target_brightness(await sensor.new_sensor(config[CONF_TARGET_BRI])))
    if CONF_SMOOTH_BRI in config:
        cg.add(var.set_out_smoothed_brightness(await sensor.new_sensor(config[CONF_SMOOTH_BRI])))
    if CONF_WIFI_CLIENTS in config:
        cg.add(var.set_out_wifi_clients(await sensor.new_sensor(config[CONF_WIFI_CLIENTS])))

    counts = [
        (CONF_TOUCH1_COUNT, 0),
        (CONF_TOUCH2_COUNT, 1),
        (CONF_HALL1_COUNT, 2),
        (CONF_HALL2_COUNT, 3),
    ]
    for key, idx in counts:
        if key in config:
            cg.add(var.set_out_count(await sensor.new_sensor(config[key]), idx))

    ages = [
        (CONF_TOUCH1_AGE, 0),
        (CONF_TOUCH2_AGE, 1),
        (CONF_HALL1_AGE, 2),
        (CONF_HALL2_AGE, 3),
    ]
    for key, idx in ages:
        if key in config:
            cg.add(var.set_out_age(await sensor.new_sensor(config[key]), idx))
