#include "cl/logger.h"
#include <stdio.h>

Logger::Logger(UartOutput *uart_output_value, Rtc *rtc_value) : uart_output(uart_output_value), rtc(rtc_value) {}

void Logger::log_event(const event_t *event, const char *msg) {
    if (event == nullptr || msg == nullptr) {
        return;
    }

    char    buffer[128];
    RtcTime time;

    if (rtc->read_time(&time)) {
        snprintf(buffer,
                 sizeof(buffer),
                 "[%04d-%02d-%02d %02d:%02d:%02d] [EVENT] [%s] %s | => %s",
                 time.year,
                 time.month,
                 time.day,
                 time.hour,
                 time.min,
                 time.sec,
                 source_names[event->source],
                 event_names[event->type],
                 msg);
    } else {
        snprintf(buffer,
                 sizeof(buffer),
                 "[RTC ERROR] [EVENT] [%s] %s | => %s",
                 source_names[event->source],
                 event_names[event->type],
                 msg);
    }

    uart_output->send(buffer);
}