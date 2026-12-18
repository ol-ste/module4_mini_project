#pragma once

#include "stm32f4xx_hal.h"
#include <stdint.h>

class AdcInput {
private:
    volatile uint16_t *dma_buffer;
    uint8_t            buffer_index;

    GPIO_TypeDef *port;
    uint16_t      pin;

public:
    AdcInput(volatile uint16_t *dma_buffer_value,
             uint8_t            buffer_index_value,
             GPIO_TypeDef      *port_value,
             uint16_t           pin_value);

    void     init();
    uint32_t read_value();
};