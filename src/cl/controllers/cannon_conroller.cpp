
#include "cl/controllers/cannon_controller.h"

CannonController::CannonController(EncoderInput *encoder_value,
                                   PwmOutput    *servo_value,
                                   EventQueue   *event_queue_value,
                                   Logger       *logger_value)
    : encoder(encoder_value), servo(servo_value), event_queue(event_queue_value), logger(logger_value) {}

void CannonController::init() {
    encoder->init();
    servo->init();

    current_position = 90;
    is_locked        = false;

    encoder->get_delta();
    update_servo();
}

void CannonController::lock() {
    is_locked = true;
    encoder->get_delta();
}

void CannonController::unlock() {
    encoder->get_delta();
    is_locked = false;
}

bool CannonController::can_handle_event(const event_t *e) {
    return e->source == SRC_COMBAT_MODE_CTRL && (e->type == EVT_TRG_HELD || e->type == EVT_TRG_ACTIVATED);
}

void CannonController::handle_event(const event_t *e) {
    if (!can_handle_event(e)) {
        return;
    }

    const char *log_msg = "";
    switch (e->type) {
    case EVT_TRG_HELD: {
        log_msg = "[CANNON_CTRL] => cannon locked";
        lock();
        break;
    }
    case EVT_TRG_ACTIVATED: {
        log_msg = "[CANNON_CTRL] => cannon unlocked";
        unlock();
        break;
    }

    default:
        break;
    }

    if (*log_msg != '\0') {
        logger->log_event(e, log_msg);
    }
}

void CannonController::handle_timer_tick() {
    if (is_locked) {
        return;
    }

    update_position();
}

void CannonController::update_position() {
    int16_t delta = encoder->get_delta();
    if (delta == 0) {
        return;
    }

    current_position += delta;

    if (current_position < POSITION_MIN) {
        current_position = POSITION_MIN;
    }

    if (current_position > POSITION_MAX) {
        current_position = POSITION_MAX;
    }

    update_servo();
}

void CannonController::update_servo() {
    uint32_t compare =
        SERVO_MIN_COMPARE + ((uint32_t)current_position * (SERVO_MAX_COMPARE - SERVO_MIN_COMPARE)) / POSITION_MAX;

    servo->set_compare(compare);
}
