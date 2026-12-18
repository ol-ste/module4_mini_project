
#pragma once

#include "cl/event_queue.h"
#include "cl/logger.h"
#include "dl/encoder_input.h"
#include "dl/pwn_output.h"

class CannonController {
private:
    EncoderInput *encoder;
    PwmOutput    *servo;
    EventQueue   *event_queue;
    Logger       *logger;

    bool is_locked = false;

    int16_t current_position = 90;

    const int16_t POSITION_MIN = 0;
    const int16_t POSITION_MAX = 180;

    const uint32_t SERVO_MIN_COMPARE = 500;
    const uint32_t SERVO_MAX_COMPARE = 2500;

    void lock();
    void unlock();

    void update_position();
    void update_servo();

public:
    CannonController(EncoderInput *encoder_value,
                     PwmOutput    *servo_value,
                     EventQueue   *event_queue_value,
                     Logger       *logger_value);

    void init();

    bool can_handle_event(const event_t *e);
    void handle_event(const event_t *e);

    void handle_timer_tick();
};
