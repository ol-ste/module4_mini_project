#pragma once

#include "stm32f4xx_hal.h"
#include <stdint.h>

#define QUEUE_SIZE 8
#define QUEUE_MASK (QUEUE_SIZE - 1)

class UartOutput {
private:
    UART_HandleTypeDef *huart;
    DMA_HandleTypeDef  *hdma_uart2_tx;

    uint8_t  head;
    uint8_t  tail;
    uint32_t dropped;
    bool     can_send = true;

    char tx_buffer[128];
    char queue[QUEUE_SIZE][128];

    int  get_next_msg(char *&out);
    bool is_empty();

public:
    UartOutput(UART_HandleTypeDef *huart_value, DMA_HandleTypeDef *hdma_uart2_tx_value);

    void init(USART_TypeDef *uart_instance, DMA_Stream_TypeDef *dma_instance, uint32_t dma_channel, IRQn_Type dma_irqn);
    int  send(char *message);
    void tx_completed();
};