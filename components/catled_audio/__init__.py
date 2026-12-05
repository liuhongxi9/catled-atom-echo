import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import microphone, sensor
from esphome.const import CONF_ID, CONF_MEASUREMENT_DURATION, CONF_MICROPHONE

DEPENDENCIES = ["microphone"]
AUTO_LOAD = ["audio"]

catled_audio_ns = cg.esphome_ns.namespace("catled_audio")
CatledAudioComponent = catled_audio_ns.class_("CatledAudioComponent", cg.Component)

CONF_VOICE_DB = "voice_db"
CONF_VOICE_NORM = "voice_norm"

CONFIG_SCHEMA = cv.All(
    cv.Schema(
        {
            cv.GenerateID(): cv.declare_id(CatledAudioComponent),
            cv.Optional(CONF_MEASUREMENT_DURATION, default="200ms"): cv.All(
                cv.positive_time_period_milliseconds,
                cv.Range(min=cv.TimePeriod(milliseconds=50), max=cv.TimePeriod(seconds=5)),
            ),
            cv.Optional(CONF_MICROPHONE, default={}): microphone.microphone_source_schema(
                min_bits_per_sample=16, max_bits_per_sample=16, max_channels=4,
            ),
            cv.Optional(CONF_VOICE_DB): sensor.sensor_schema(
                unit_of_measurement="dB", accuracy_decimals=1,
            ),
            cv.Optional(CONF_VOICE_NORM): sensor.sensor_schema(
                accuracy_decimals=3,
            ),
        }
    ).extend(cv.COMPONENT_SCHEMA),
)

FINAL_VALIDATE_SCHEMA = cv.Schema(
    {
        cv.Required(CONF_MICROPHONE): microphone.final_validate_microphone_source_schema("catled_audio"),
    },
    extra=cv.ALLOW_EXTRA,
)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)

    mic_source = await microphone.microphone_source_to_code(
        config[CONF_MICROPHONE], passive=False
    )
    cg.add(var.set_microphone_source(mic_source))
    cg.add(var.set_measurement_duration_ms(config[CONF_MEASUREMENT_DURATION]))

    if CONF_VOICE_DB in config:
        s = await sensor.new_sensor(config[CONF_VOICE_DB])
        cg.add(var.set_voice_db_sensor(s))
    if CONF_VOICE_NORM in config:
        s = await sensor.new_sensor(config[CONF_VOICE_NORM])
        cg.add(var.set_voice_norm_sensor(s))
