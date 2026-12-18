
#include "dl/encoder_input.h"

extern "C" void Error_Handler(void);

EncoderInput::EncoderInput(TIM_HandleTypeDef *htim_value,
                           GPIO_TypeDef      *port_value,
                           uint16_t           pin_a_value,
                           uint16_t           pin_b_value,
                           uint32_t           alternate_function_value)
    : htim(htim_value), encoder_port(port_value), encoder_pin_a(pin_a_value), encoder_pin_b(pin_b_value),
      alternate_function(alternate_function_value), last_count(0) {}

void EncoderInput::init() {
    GPIO_InitTypeDef gpio = {};

    gpio.Pin       = encoder_pin_a | encoder_pin_b;
    gpio.Mode      = GPIO_MODE_AF_PP;
    gpio.Pull      = GPIO_PULLUP;
    gpio.Speed     = GPIO_SPEED_FREQ_LOW;
    gpio.Alternate = alternate_function;

    HAL_GPIO_Init(encoder_port, &gpio);

    TIM_Encoder_InitTypeDef encoder = {};
    encoder.EncoderMode             = TIM_ENCODERMODE_TI12;
    encoder.IC1Polarity             = TIM_ICPOLARITY_RISING;
    encoder.IC1Selection            = TIM_ICSELECTION_DIRECTTI;
    encoder.IC1Prescaler            = TIM_ICPSC_DIV1;
    encoder.IC1Filter               = 15;

    encoder.IC2Polarity  = TIM_ICPOLARITY_RISING;
    encoder.IC2Selection = TIM_ICSELECTION_DIRECTTI;
    encoder.IC2Prescaler = TIM_ICPSC_DIV1;
    encoder.IC2Filter    = 15;

    HAL_TIM_Encoder_Init(htim, &encoder);
    __HAL_TIM_SET_COUNTER(htim, 0);
    HAL_TIM_Encoder_Start(htim, TIM_CHANNEL_ALL);

    last_count = 0;
}

int16_t EncoderInput::get_delta() {
    uint16_t current_count = __HAL_TIM_GET_COUNTER(htim);

    int16_t delta = (int16_t)(current_count - last_count);

    last_count = current_count;

    return delta;
}

uint16_t EncoderInput::get_count() {
    return (uint16_t)__HAL_TIM_GET_COUNTER(htim);
}
