
#pragma once

#include "stm32f4xx_hal.h"
#include <stdint.h>

class PwmOutput {
private:
    TIM_HandleTypeDef *htim;

    uint32_t channel;

    GPIO_TypeDef *pwm_port;
    uint16_t      pwm_pin;

    uint32_t alternate_function;

public:
    PwmOutput(TIM_HandleTypeDef *htim_value,
              uint32_t           channel_value,
              GPIO_TypeDef      *pwm_port_value,
              uint16_t           pwm_pin_value,
              uint32_t           alternate_function_value);

    void init();

    void set_compare(uint32_t value);

    void set_compare_from_adc_value(uint32_t adc_value);
};
