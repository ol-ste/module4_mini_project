#pragma once

#include "cl/filters/moving_average.h"
#include "dl/adc_input.h"
#include "dl/pwn_output.h"

class EngineController {
private:
    AdcInput  *sensor;
    PwmOutput *engine;

    MovingAverage filter;

    uint32_t last_sensor_value = 0;

public:
    EngineController(AdcInput *sensor_value, PwmOutput *engine_value);

    void init();
    void handle_timer_tick();
};
