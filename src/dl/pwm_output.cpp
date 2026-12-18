
#include "dl/config.h"
#include "dl/pwn_output.h"

extern "C" void Error_Handler(void);

PwmOutput::PwmOutput(TIM_HandleTypeDef *htim_value,
                     uint32_t           channel_value,
                     GPIO_TypeDef      *pwm_port_value,
                     uint16_t           pwm_pin_value,
                     uint32_t           alternate_function_value)
    : htim(htim_value), channel(channel_value), pwm_port(pwm_port_value), pwm_pin(pwm_pin_value),
      alternate_function(alternate_function_value) {}

void PwmOutput::init() {
    GPIO_InitTypeDef g = {};

    g.Pin       = pwm_pin;
    g.Mode      = GPIO_MODE_AF_PP;
    g.Pull      = GPIO_NOPULL;
    g.Speed     = GPIO_SPEED_FREQ_LOW;
    g.Alternate = alternate_function;

    HAL_GPIO_Init(pwm_port, &g);

    if (HAL_TIM_PWM_Init(htim) != HAL_OK) {
        Error_Handler();
    }

    TIM_OC_InitTypeDef oc = {};

    oc.OCMode     = TIM_OCMODE_PWM1;
    oc.Pulse      = 0;
    oc.OCPolarity = TIM_OCPOLARITY_HIGH;
    oc.OCFastMode = DISABLE;

    if (HAL_TIM_PWM_ConfigChannel(htim, &oc, channel) != HAL_OK) {
        Error_Handler();
    }

    if (HAL_TIM_PWM_Start(htim, channel) != HAL_OK) {
        Error_Handler();
    }
}

void PwmOutput::set_compare(uint32_t value) {
    __HAL_TIM_SET_COMPARE(htim, channel, value);
}

void PwmOutput::set_compare_from_adc_value(uint32_t adc_value) {
    uint32_t arr = htim->Init.Period;

    uint32_t pwm_value = adc_value * (arr + 1) / (MAX_ADC_VALUE + 1);

    set_compare(pwm_value);
}
