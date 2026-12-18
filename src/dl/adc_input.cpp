#include "dl/adc_input.h"

#define ADC_MAX_VALUE 4095u
#define VREFINT_CAL   (*(const uint16_t *)0x1FFF7A2A)

AdcInput::AdcInput(volatile uint16_t *dma_buffer_value,
                   uint8_t            buffer_index_value,
                   GPIO_TypeDef      *port_value,
                   uint16_t           pin_value)
    : dma_buffer(dma_buffer_value), buffer_index(buffer_index_value), port(port_value), pin(pin_value) {}

void AdcInput::init() {
    GPIO_InitTypeDef gpio = {};

    gpio.Pin  = pin;
    gpio.Mode = GPIO_MODE_ANALOG;
    gpio.Pull = GPIO_NOPULL;

    HAL_GPIO_Init(port, &gpio);
}

uint32_t AdcInput::read_value() {
    uint32_t raw_value  = dma_buffer[buffer_index];
    uint32_t vref_value = dma_buffer[2];

    if (vref_value == 0u) {
        return 0u;
    }

    return (raw_value * VREFINT_CAL) / vref_value;
}