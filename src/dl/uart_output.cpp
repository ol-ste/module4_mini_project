#include "dl/uart_output.h"
#include "stm32f4xx_hal.h"
#include <stdio.h>
#include <string.h>

extern "C" void Error_Handler(void);

UartOutput::UartOutput(UART_HandleTypeDef *huart_value, DMA_HandleTypeDef *hdma_uart2_tx_value)
    : huart(huart_value), hdma_uart2_tx(hdma_uart2_tx_value) {
    head    = 0;
    tail    = 0;
    dropped = 0;
}

void UartOutput::init(USART_TypeDef      *uart_instance,
                      DMA_Stream_TypeDef *dma_instance,
                      uint32_t            dma_channel,
                      IRQn_Type           dma_irqn) {
    huart->Instance          = uart_instance;
    huart->Init.BaudRate     = 115200;
    huart->Init.WordLength   = UART_WORDLENGTH_8B;
    huart->Init.StopBits     = UART_STOPBITS_1;
    huart->Init.Parity       = UART_PARITY_NONE;
    huart->Init.Mode         = UART_MODE_TX;
    huart->Init.HwFlowCtl    = UART_HWCONTROL_NONE;
    huart->Init.OverSampling = UART_OVERSAMPLING_16;

    if (HAL_UART_Init(huart) != HAL_OK) {
        Error_Handler();
    }

    HAL_NVIC_SetPriority(USART2_IRQn, 2, 0);
    HAL_NVIC_EnableIRQ(USART2_IRQn);

    hdma_uart2_tx->Instance                 = dma_instance;
    hdma_uart2_tx->Init.Channel             = dma_channel;
    hdma_uart2_tx->Init.Direction           = DMA_MEMORY_TO_PERIPH;
    hdma_uart2_tx->Init.PeriphInc           = DMA_PINC_DISABLE;
    hdma_uart2_tx->Init.MemInc              = DMA_MINC_ENABLE;
    hdma_uart2_tx->Init.PeriphDataAlignment = DMA_PDATAALIGN_BYTE;
    hdma_uart2_tx->Init.MemDataAlignment    = DMA_MDATAALIGN_BYTE;
    hdma_uart2_tx->Init.Mode                = DMA_NORMAL;
    hdma_uart2_tx->Init.Priority            = DMA_PRIORITY_LOW;
    hdma_uart2_tx->Init.FIFOMode            = DMA_FIFOMODE_DISABLE;

    if (HAL_DMA_Init(hdma_uart2_tx) != HAL_OK) {
        Error_Handler();
    }
    __HAL_LINKDMA(huart, hdmatx, *hdma_uart2_tx);

    HAL_NVIC_SetPriority(dma_irqn, 2, 0);
    HAL_NVIC_EnableIRQ(dma_irqn);
}

int UartOutput::send(char *message) {
    if (can_send) {
        can_send = false;

        snprintf(tx_buffer, sizeof(tx_buffer), "%s\n", message);

        if (HAL_UART_Transmit_DMA(huart, (uint8_t *)tx_buffer, strlen(tx_buffer)) != HAL_OK) {
            can_send = true;
            return -1;
        }
    } else {
        uint8_t next = (uint8_t)((head + 1u) & QUEUE_MASK);
        if (next == tail) {
            dropped++;
            return -1;
        }

        snprintf(queue[head], sizeof(queue[head]), "%s", message);
        head = next;
    }

    return 0;
}

void UartOutput::tx_completed() {
    char *out;

    can_send = true;
    if (get_next_msg(out) == 0) {
        send(out);
    }
}

int UartOutput::get_next_msg(char *&out) {
    if (is_empty()) {
        return -1;
    }

    out  = queue[tail];
    tail = (uint8_t)((tail + 1u) & QUEUE_MASK);

    return 0;
}

bool UartOutput::is_empty() {
    return head == tail;
}
