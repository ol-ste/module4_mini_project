
#pragma once

#include "stm32f4xx_hal.h"

class AdcInput {
public:
    AdcInput(ADC_HandleTypeDef *hadc_value, uint32_t adc_channel_value, GPIO_TypeDef *port_value, uint16_t pin_value);

    void     init();
    uint32_t read_value();

private:
    ADC_HandleTypeDef *hadc;
    uint32_t           adc_channel;
    GPIO_TypeDef      *port;
    uint16_t           pin;
};
