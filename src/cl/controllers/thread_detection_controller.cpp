#include "cl/controllers/thread_detection_controller.h"
#include "cl/config.h"
#include "cl/event.h"
#include "cl/event_queue.h"

ThreadDetectionController::ThreadDetectionController(AdcInput   *sensor_value,
                                                     Led        *low_thread_indicator_value,
                                                     Led        *high_thread_indicator_value,
                                                     EventQueue *event_queue_value,
                                                     Logger     *logger_value)
    : sensor(sensor_value), low_thread_indicator(low_thread_indicator_value),
      high_thread_indicator(high_thread_indicator_value), event_queue(event_queue_value), logger(logger_value) {}

void ThreadDetectionController::init() {
    sensor->init();
    low_thread_indicator->init();
    high_thread_indicator->init();

    uint32_t sensor_init_value = sensor->read_value();
    filter.init(sensor_init_value);
}

void ThreadDetectionController::handle_timer_tick() {
    uint32_t sensor_value = filter.get_value(sensor->read_value());
    if (sensor_value >= HIGH_THREAD_THRESHOLD) {
        event_queue->post_event(SRC_THREAD_DETECTION_CTRL, EVT_TRG_BG);
    } else if (sensor_value >= LOW_THREAD_THRESHOLD) {
        event_queue->post_event(SRC_THREAD_DETECTION_CTRL, EVT_TRG_SM);
    }

    if (action_duration_ms != 0 && --action_duration_ms == 0u) {
        event_queue->post_event(SRC_THREAD_DETECTION_CTRL, EVT_TIMEOUT);
    }
}

bool ThreadDetectionController::can_handle_event(const event_t *e) {
    return e->source == SRC_THREAD_DETECTION_CTRL || (e->source == SRC_THERMAL_DECOYS_CTRL && e->type == EVT_TRG_HELD);
}

void ThreadDetectionController::handle_event(const event_t *e) {
    if (!can_handle_event(e)) {
        return;
    }
    bool thermalDecoyFired = e->source == SRC_THERMAL_DECOYS_CTRL && e->type == EVT_TRG_HELD;

    const char *log_msg = "";
    switch (current_state) {
    case ST_THD_IDLE:
        if (EVT_TRG_SM == e->type) {
            log_msg = "enemy targeting detected";
            enter_low_thread();
        } else if (EVT_TRG_BG == e->type) {
            log_msg = "enemy targeting completed";
            enter_high_thread();
        }
        break;
    case ST_THD_LOW_THREAD_DETECTED:
        if (thermalDecoyFired) {
            log_msg = "[THREAD_DETECTION_CTRL] => start idle";
            enter_idle();
        } else if (EVT_TIMEOUT == e->type) {
            continue_low_thread_indicating();
        } else if (EVT_TRG_BG == e->type) {
            log_msg = "enemy targeting completed";
            enter_high_thread();
        }
        break;
    case ST_THD_HIGH_THREAD_DETECTED:
        if (thermalDecoyFired) {
            log_msg = "[THREAD_DETECTION_CTRL] => start idle";
            enter_idle();
        }
        break;
    }

    if (*log_msg != '\0') {
        logger->log_event(e, log_msg);
    }
}

void ThreadDetectionController::enter_idle() {
    current_state = ST_THD_IDLE;
    reset_internal_states();

    low_thread_indicator->off();
    high_thread_indicator->off();
}

void ThreadDetectionController::enter_low_thread() {
    current_state = ST_THD_LOW_THREAD_DETECTED;
    reset_internal_states();

    continue_low_thread_indicating();
}

void ThreadDetectionController::enter_high_thread() {
    current_state = ST_THD_HIGH_THREAD_DETECTED;
    reset_internal_states();

    low_thread_indicator->off();
    high_thread_indicator->on();
}

void ThreadDetectionController::continue_low_thread_indicating() {
    low_thread_indicating_state = !low_thread_indicating_state;
    low_thread_indicating_state ? low_thread_indicator->on() : low_thread_indicator->off();
    set_action_duration(DEFAULT_ACTION_DURATION_MS);
}

void ThreadDetectionController::reset_internal_states() {
    low_thread_indicating_state = false;
    action_duration_ms          = 0;
}

void ThreadDetectionController::set_action_duration(uint32_t ms) {
    uint32_t primask = __get_PRIMASK();
    __disable_irq();
    action_duration_ms = ms;
    __set_PRIMASK(primask);
}