
#include "bl/application.h"
#include "bl/config.h"

#include "cl/controllers/cannon_controller.h"
#include "cl/controllers/combat_mode_controller.h"
#include "cl/controllers/engine_controller.h"
#include "cl/controllers/thermal_decoys_controller.h"
#include "cl/controllers/thread_detection_controller.h"
#include "cl/event_queue.h"

#include "cl/logger.h"
#include "dl/adc_input.h"
#include "dl/button.h"
#include "dl/encoder_input.h"
#include "dl/led.h"
#include "dl/pwn_output.h"
#include "dl/relay.h"
#include "dl/rtc.h"
#include "dl/uart_output.h"

#include "stm32f4xx_hal.h"

#include <stdio.h>

static I2C_HandleTypeDef hi2c1;
static Rtc               rtc(&hi2c1);

UART_HandleTypeDef huart2;
DMA_HandleTypeDef  hdma_uart2_tx;

static ADC_HandleTypeDef hadc1;
static DMA_HandleTypeDef hdma_adc1;
static volatile uint16_t adc_dma_buffer[3];

static UartOutput uart2_output(&huart2, &hdma_uart2_tx);
static Logger     logger(&uart2_output, &rtc);

static EventQueue event_queue;

static TIM_HandleTypeDef thermal_decoys_htim;
static Button            thermal_decoys_trg(THERMAL_DECOY_TRG_PORT, THERMAL_DECOY_TRG_PIN, 1, THERMAL_DECOY_TRG_IRQN);
static Relay             thermal_decoy(RELAY_PORT, RELAY_PIN);
static ThermalDecoysController thermal_decoys_ctrl(&thermal_decoys_trg, &thermal_decoy, &event_queue, &logger);

static TIM_HandleTypeDef    combat_mode_htim;
static Button               combat_mode_trg(COMBAT_MODE_TRG_PORT, COMBAT_MODE_TRG_PIN, 2, COMBAT_MODE_TRG_IRQN);
static Led                  combat_mode_action_indicator(GREEN_LED_PORT, GREEN_LED_PIN);
static CombatModeController combat_mode_ctrl(&combat_mode_trg, &combat_mode_action_indicator, &event_queue, &logger);

static ADC_HandleTypeDef *thread_detection_adc = &hadc1;
static AdcInput thread_detection_sensor(adc_dma_buffer, 0, THREAD_DETECTION_SENSOR_PORT, THREAD_DETECTION_SENSOR_PIN);
static Led      low_thread_action_indicator(YELLOW_LED_PORT, YELLOW_LED_PIN);
static Led      high_thread_action_indicator(RED_LED_PORT, RED_LED_PIN);
static ThreadDetectionController thread_detection_ctrl(
    &thread_detection_sensor, &low_thread_action_indicator, &high_thread_action_indicator, &event_queue, &logger);

static TIM_HandleTypeDef pwm_htim;
static AdcInput          engine_sensor(adc_dma_buffer, 1, ENGINE_SENSOR_PORT, ENGINE_SENSOR_PIN);
static PwmOutput         engine_output(&pwm_htim, TIM_CHANNEL_2, ENGINE_PORT, ENGINE_PIN, GPIO_AF1_TIM2);
static EngineController  engine_ctrl(&engine_sensor, &engine_output);

static TIM_HandleTypeDef cannon_encoder_htim;
static EncoderInput      cannon_encoder(&cannon_encoder_htim, GPIOB, GPIO_PIN_6, GPIO_PIN_7, GPIO_AF2_TIM4);
static TIM_HandleTypeDef cannon_servo_htim;
static PwmOutput         cannon_servo(&cannon_servo_htim, TIM_CHANNEL_2, GPIOA, GPIO_PIN_9, GPIO_AF1_TIM1);
static CannonController  cannon_ctrl(&cannon_encoder, &cannon_servo, &event_queue, &logger);

static TIM_HandleTypeDef common_htim;

extern "C" void Error_Handler(void);

// ======================= Hardware init =======================

static void clocks_init() {
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_I2C1_CLK_ENABLE();
    __HAL_RCC_ADC1_CLK_ENABLE();
    __HAL_RCC_DMA2_CLK_ENABLE();
    __HAL_RCC_USART2_CLK_ENABLE();
    __HAL_RCC_DMA1_CLK_ENABLE();
}

static void usb_2_ttl_init() {
    GPIO_InitTypeDef g = {0};

    g.Pin       = USB_2_TTL_TX_PIN;
    g.Mode      = GPIO_MODE_AF_PP;
    g.Pull      = GPIO_PULLUP;
    g.Speed     = GPIO_SPEED_FREQ_VERY_HIGH;
    g.Alternate = GPIO_AF7_USART2;
    HAL_GPIO_Init(USB_2_TTL_PORT, &g);
}

static void add_channel(uint32_t channel, uint32_t rank) {
    ADC_ChannelConfTypeDef c = {};

    c.Channel      = channel;
    c.Rank         = rank;
    c.SamplingTime = ADC_SAMPLETIME_480CYCLES;

    if (HAL_ADC_ConfigChannel(&hadc1, &c) != HAL_OK) {
        Error_Handler();
    }
}

static void adc_init() {
    hadc1.Instance                   = ADC1;
    hadc1.Init.ClockPrescaler        = ADC_CLOCK_SYNC_PCLK_DIV4;
    hadc1.Init.Resolution            = ADC_RESOLUTION_12B;
    hadc1.Init.DataAlign             = ADC_DATAALIGN_RIGHT;
    hadc1.Init.ScanConvMode          = ENABLE;
    hadc1.Init.ContinuousConvMode    = ENABLE;
    hadc1.Init.DiscontinuousConvMode = DISABLE;
    hadc1.Init.ExternalTrigConvEdge  = ADC_EXTERNALTRIGCONVEDGE_NONE;
    hadc1.Init.ExternalTrigConv      = ADC_SOFTWARE_START;
    hadc1.Init.NbrOfConversion       = 3;
    hadc1.Init.DMAContinuousRequests = ENABLE;
    hadc1.Init.EOCSelection          = ADC_EOC_SEQ_CONV;

    if (HAL_ADC_Init(&hadc1) != HAL_OK) {
        Error_Handler();
    }

    add_channel(ADC_CHANNEL_3, 1);
    add_channel(ADC_CHANNEL_8, 2);
    add_channel(ADC_CHANNEL_VREFINT, 3);
}

static void adc_dma_init() {
    hdma_adc1.Instance                 = DMA2_Stream0;
    hdma_adc1.Init.Channel             = DMA_CHANNEL_0;
    hdma_adc1.Init.Direction           = DMA_PERIPH_TO_MEMORY;
    hdma_adc1.Init.PeriphInc           = DMA_PINC_DISABLE;
    hdma_adc1.Init.MemInc              = DMA_MINC_ENABLE;
    hdma_adc1.Init.PeriphDataAlignment = DMA_PDATAALIGN_HALFWORD;
    hdma_adc1.Init.MemDataAlignment    = DMA_MDATAALIGN_HALFWORD;
    hdma_adc1.Init.Mode                = DMA_CIRCULAR;
    hdma_adc1.Init.Priority            = DMA_PRIORITY_HIGH;
    hdma_adc1.Init.FIFOMode            = DMA_FIFOMODE_DISABLE;

    if (HAL_DMA_Init(&hdma_adc1) != HAL_OK) {
        Error_Handler();
    }

    __HAL_LINKDMA(&hadc1, DMA_Handle, hdma_adc1);

    HAL_NVIC_SetPriority(DMA2_Stream0_IRQn, 1, 0);
    HAL_NVIC_EnableIRQ(DMA2_Stream0_IRQn);

    if (HAL_ADC_Start_DMA(&hadc1, (uint32_t *)adc_dma_buffer, 3) != HAL_OK) {
        Error_Handler();
    }
}

static void uart2_dma_init(void) {
    rtc.init(RTC_PORT, RTC_PIN_SCL, RTC_PIN_SDA);
    uart2_output.init(USART2, DMA1_Stream6, DMA_CHANNEL_4, DMA1_Stream6_IRQn);
}

// ======================= Base timer init =======================

static void timer_init(TIM_HandleTypeDef *htim, TIM_TypeDef *tim_instance, uint32_t prescaler, uint32_t period) {
    htim->Instance               = tim_instance;
    htim->Init.Prescaler         = prescaler - 1;
    htim->Init.CounterMode       = TIM_COUNTERMODE_UP;
    htim->Init.Period            = period - 1;
    htim->Init.ClockDivision     = TIM_CLOCKDIVISION_DIV1;
    htim->Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;

    if (HAL_TIM_Base_Init(htim) != HAL_OK) {
        Error_Handler();
    }
}

static void timer_start_interrupt(TIM_HandleTypeDef *htim, IRQn_Type tim_irqn, uint32_t priority) {
    HAL_NVIC_SetPriority(tim_irqn, priority, 0);
    HAL_NVIC_EnableIRQ(tim_irqn);

    __HAL_TIM_CLEAR_FLAG(htim, TIM_FLAG_UPDATE);

    if (HAL_TIM_Base_Start_IT(htim) != HAL_OK) {
        Error_Handler();
    }
}

// ======================= Timers init =======================

static void timers_init() {
    __HAL_RCC_TIM2_CLK_ENABLE();
    timer_init(&pwm_htim, TIM2, 16, 1000);

    __HAL_RCC_TIM1_CLK_ENABLE();
    timer_init(&cannon_servo_htim, TIM1, 16, 20000);

    __HAL_RCC_TIM3_CLK_ENABLE();
    timer_init(&combat_mode_htim, TIM3, 1600, 10);
    timer_start_interrupt(&combat_mode_htim, TIM3_IRQn, 2);

    __HAL_RCC_TIM4_CLK_ENABLE();
    timer_init(&cannon_encoder_htim, TIM4, 1, 65536);

    __HAL_RCC_TIM5_CLK_ENABLE();
    timer_init(&thermal_decoys_htim, TIM5, 1600, 10);
    timer_start_interrupt(&thermal_decoys_htim, TIM5_IRQn, 1);

    __HAL_RCC_TIM9_CLK_ENABLE();
    timer_init(&common_htim, TIM9, 1600, 25);
    timer_start_interrupt(&common_htim, TIM1_BRK_TIM9_IRQn, 2);
}

// ======================= ISRs =======================

extern "C" {

void EXTI0_IRQHandler(void) {
    HAL_GPIO_EXTI_IRQHandler(thermal_decoys_trg.pin);
}
void EXTI4_IRQHandler(void) {
    HAL_GPIO_EXTI_IRQHandler(combat_mode_trg.pin);
}

void TIM3_IRQHandler(void) {
    HAL_TIM_IRQHandler(&combat_mode_htim);
}
void TIM5_IRQHandler(void) {
    HAL_TIM_IRQHandler(&thermal_decoys_htim);
}
void TIM1_BRK_TIM9_IRQHandler(void) {
    HAL_TIM_IRQHandler(&common_htim);
}

void USART2_IRQHandler(void) {
    HAL_UART_IRQHandler(&huart2);
}
void DMA1_Stream6_IRQHandler(void) {
    HAL_DMA_IRQHandler(&hdma_uart2_tx);
}
void DMA2_Stream0_IRQHandler(void) {
    HAL_DMA_IRQHandler(&hdma_adc1);
}
void I2C1_ER_IRQHandler(void) {
    HAL_I2C_ER_IRQHandler(&hi2c1);
}
void I2C1_EV_IRQHandler(void) {
    HAL_I2C_EV_IRQHandler(&hi2c1);
}

// ======================= HAL callbacks =======================

void HAL_I2C_MemRxCpltCallback(I2C_HandleTypeDef *hi2c) {
    if (hi2c == &hi2c1) {
        rtc.on_read_complete();
    }
}
void HAL_I2C_MemTxCpltCallback(I2C_HandleTypeDef *hi2c) {
    if (hi2c == &hi2c1) {
        rtc.on_write_complete();
    }
}
void HAL_I2C_ErrorCallback(I2C_HandleTypeDef *hi2c) {
    if (hi2c == &hi2c1) {
        rtc.on_read_error();
    }
}

void HAL_GPIO_EXTI_Callback(uint16_t pin) {
    if (thermal_decoys_ctrl.can_handle_trigger(pin)) {
        thermal_decoys_ctrl.handle_trigger(pin);
    }
    if (combat_mode_ctrl.can_handle_trigger(pin)) {
        combat_mode_ctrl.handle_trigger(pin);
    }
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim) {
    if (thermal_decoys_htim.Instance == htim->Instance) {
        thermal_decoys_ctrl.handle_timer_tick();
    }
    if (combat_mode_htim.Instance == htim->Instance) {
        combat_mode_ctrl.handle_timer_tick();
    }
    if (common_htim.Instance == htim->Instance) {
        thread_detection_ctrl.handle_timer_tick();
        engine_ctrl.handle_timer_tick();
        cannon_ctrl.handle_timer_tick();
        rtc.request_time();
    }
}

void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart) {
    if (huart->Instance == huart2.Instance) {
        uart2_output.tx_completed();
    }
}

} // extern "C"

// ======================= Public API =======================

void application_init() {
    clocks_init();
    adc_init();
    adc_dma_init();
    timers_init();
    usb_2_ttl_init();
    uart2_dma_init();

    thermal_decoys_ctrl.init();
    combat_mode_ctrl.init();
    thread_detection_ctrl.init();
    engine_ctrl.init();
    cannon_ctrl.init();

    // RtcTime initial_time = {2026, 12, 19, 00, 49, 30};
    // rtc.set_time(&initial_time);
}

bool application_has_pending_events() {
    return !event_queue.is_empty();
}

void application_process_next_event() {
    event_t evt;
    if (event_queue.get_event(&evt) == 0) {
        if (thermal_decoys_ctrl.can_handle_event(&evt)) {
            thermal_decoys_ctrl.handle_event(&evt);
        }
        if (combat_mode_ctrl.can_handle_event(&evt)) {
            combat_mode_ctrl.handle_event(&evt);
        }
        if (thread_detection_ctrl.can_handle_event(&evt)) {
            thread_detection_ctrl.handle_event(&evt);
        }
        if (cannon_ctrl.can_handle_event(&evt)) {
            cannon_ctrl.handle_event(&evt);
        }
    }
}
