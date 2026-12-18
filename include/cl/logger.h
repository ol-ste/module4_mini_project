#pragma once

#include "cl/event.h"
#include "dl/rtc.h"
#include "dl/uart_output.h"

class Logger {
private:
    UartOutput *uart_output;
    Rtc        *rtc;

    static constexpr char *event_names[]  = {"NONE", "TRG_ACTIVATED", "TRG_HELD", "TIMEOUT", "TRG_SM", "TRG_BG"};
    static constexpr char *source_names[] = {
        "UNKNOWN", "THERMAL_DECOYS_CTRL", "COMBAT_MODE_CTRL", "THREAD_DETECTION_CTRL"};

public:
    Logger(UartOutput *uart_output_value, Rtc *rtc_value);

    void log_event(const event_t *event, const char *msg);
};
