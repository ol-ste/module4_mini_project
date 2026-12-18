#pragma once

#include "cl/config.h"
#include <stdint.h>

class MovingAverage {
private:
    volatile uint32_t readings[AVG_WINDOW_SIZE];
    volatile uint8_t  idx = 0;
    volatile uint32_t sum = 0;

public:
    void     init(uint32_t initData);
    uint32_t get_value(uint32_t rawData);
};
