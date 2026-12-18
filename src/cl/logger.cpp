#include "cl/logger.h"
#include <stdio.h>

Logger::Logger(UartOutput *uart_output_value) : uart_output(uart_output_value) {}

void Logger::log_event(const event_t *event, const char *msg) {
    char buffer[128];

    snprintf(
        buffer, sizeof(buffer), "[EVENT] [%s] %s | => %s", source_names[event->source], event_names[event->type], msg);

    uart_output->send(buffer);
}