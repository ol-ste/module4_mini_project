
#include "dl/adc_input.h"

extern "C" void Error_Handler(void);

AdcInput::AdcInput(ADC_HandleTypeDef *hadc_value,
                   uint32_t           adc_channel_value,
                   GPIO_TypeDef      *port_value,
                   uint16_t           pin_value)
    : hadc(hadc_value), adc_channel(adc_channel_value), port(port_value), pin(pin_value) {}

void AdcInput::init() {
    GPIO_InitTypeDef gpio = {};

    gpio.Pin  = pin;
    gpio.Mode = GPIO_MODE_ANALOG;
    gpio.Pull = GPIO_NOPULL;

    HAL_GPIO_Init(port, &gpio);
}

uint32_t AdcInput::read_value() {
    ADC_ChannelConfTypeDef ch = {};
    ch.Channel                = adc_channel;
    ch.Rank                   = 1;
    ch.SamplingTime           = ADC_SAMPLETIME_84CYCLES;
    HAL_ADC_ConfigChannel(hadc, &ch);
    HAL_ADC_Start(hadc);

    HAL_ADC_PollForConversion(hadc, 10);

    uint32_t value = HAL_ADC_GetValue(hadc);

    HAL_ADC_Stop(hadc);

    return value;
}
