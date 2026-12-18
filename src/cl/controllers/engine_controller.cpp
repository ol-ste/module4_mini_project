#include "cl/controllers/engine_controller.h"

EngineController::EngineController(AdcInput *sensor_value, PwmOutput *engine_value)
    : sensor(sensor_value), engine(engine_value) {}

void EngineController::init() {
    sensor->init();
    engine->init();

    uint32_t sensor_init_value = sensor->read_value();
    filter.init(sensor_init_value);
}

void EngineController::handle_timer_tick() {
    uint32_t raw_sensor_value = sensor->read_value();
    uint32_t sensor_value     = filter.get_value(raw_sensor_value);

    if (sensor_value == last_sensor_value) {
        return;
    }
    last_sensor_value = sensor_value;
    engine->set_compare_from_adc_value(sensor_value);
}