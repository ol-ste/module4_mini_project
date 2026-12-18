#pragma once

#include "cl/event_queue.h"
#include "cl/filters/moving_average.h"
#include "cl/logger.h"
#include "dl/adc_input.h"
#include "dl/led.h"

typedef enum {
    ST_THD_IDLE,
    ST_THD_LOW_THREAD_DETECTED,
    ST_THD_HIGH_THREAD_DETECTED,
} thread_detection_state_t;

class ThreadDetectionController {
private:
    AdcInput     *sensor;
    Led          *low_thread_indicator;
    Led          *high_thread_indicator;
    EventQueue   *event_queue;
    MovingAverage filter;
    Logger       *logger;

    const uint16_t LOW_THREAD_THRESHOLD  = 3500;
    const uint16_t HIGH_THREAD_THRESHOLD = 3800;

    volatile thread_detection_state_t current_state = ST_THD_IDLE;

    volatile bool     low_thread_indicating_state = false;
    volatile uint32_t action_duration_ms          = 0;

    void enter_idle();
    void enter_low_thread();
    void enter_high_thread();

    void continue_low_thread_indicating();
    void reset_internal_states();
    void set_action_duration(uint32_t ms);

public:
    ThreadDetectionController(AdcInput   *sensor_value,
                              Led        *low_thread_indicator_value,
                              Led        *high_thread_indicator_value,
                              EventQueue *event_queue_value,
                              Logger     *logger_value);

    void init();

    bool can_handle_event(const event_t *e);
    void handle_event(const event_t *e);

    void handle_timer_tick();
};
