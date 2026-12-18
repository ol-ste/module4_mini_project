
#pragma once

#include "stm32f4xx_hal.h"
#include <stdint.h>

class EncoderInput {
public:
    EncoderInput(TIM_HandleTypeDef *htim_value,
                 GPIO_TypeDef      *port_value,
                 uint16_t           pin_a_value,
                 uint16_t           pin_b_value,
                 uint32_t           alternate_function_value);

    void init();

    int16_t  get_delta();
    uint16_t get_count();

private:
    TIM_HandleTypeDef *htim;

    GPIO_TypeDef *encoder_port;
    uint16_t      encoder_pin_a;
    uint16_t      encoder_pin_b;
    uint32_t      alternate_function;

    uint16_t last_count;
};
