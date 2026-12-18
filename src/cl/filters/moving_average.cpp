#include "cl/filters/moving_average.h"

void MovingAverage::init(uint32_t initData) {
    for (uint8_t i = 0; i < AVG_WINDOW_SIZE; i++) {
        readings[i] = initData;
        sum += initData;
    }
}

uint32_t MovingAverage::get_value(uint32_t rawData) {
    sum -= readings[idx];
    sum += rawData;
    readings[idx] = rawData;
    idx++;

    if (idx >= AVG_WINDOW_SIZE) {
        idx = 0;
    }

    return sum / AVG_WINDOW_SIZE;
}