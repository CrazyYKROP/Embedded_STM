#include "stm32f4xx_hal.h"
#include <stdbool.h>

UART_HandleTypeDef huart1; // link to esp32s3

// USART1 Init: PA9 (TX), PA10 (RX)
static void MX_USART1_UART_Init(void)
{
    huart1.Instance = USART1;
    huart1.Init.BaudRate = 115200;
    huart1.Init.WordLength = UART_WORDLENGTH_8B;
    huart1.Init.StopBits = UART_STOPBITS_1;
    huart1.Init.Parity = UART_PARITY_NONE;
    huart1.Init.Mode = UART_MODE_TX_RX;
    huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
    huart1.Init.OverSampling = UART_OVERSAMPLING_16;
    HAL_UART_Init(&huart1);
}

// Required by STM32Cube HAL for HAL_Delay() and timeouts
void SysTick_Handler(void)
{
    HAL_IncTick();
}


void HAL_UART_MspInit(UART_HandleTypeDef *uartPort)
{
    if (uartPort->Instance == USART1) {
        __HAL_RCC_USART1_CLK_ENABLE();
        __HAL_RCC_GPIOA_CLK_ENABLE();
        GPIO_InitTypeDef gpioTxRx = {
            .Pin = GPIO_PIN_9 | GPIO_PIN_10, .Mode = GPIO_MODE_AF_PP,
            .Speed = GPIO_SPEED_FREQ_VERY_HIGH, .Alternate = GPIO_AF7_USART1,
        };
        HAL_GPIO_Init(GPIOA, &gpioTxRx);
    }
}

int main(void)
{
    HAL_Init();
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_SET);
    GPIO_InitTypeDef gpioLed = {
        .Pin = GPIO_PIN_13, .Mode = GPIO_MODE_OUTPUT_PP, .Speed = GPIO_SPEED_FREQ_LOW,
    };
    GPIO_InitTypeDef gpioButton = {.Pin = GPIO_PIN_0, .Mode = GPIO_MODE_INPUT, .Pull = GPIO_PULLUP};
    HAL_GPIO_Init(GPIOC, &gpioLed);
    HAL_GPIO_Init(GPIOA, &gpioButton);
    MX_USART1_UART_Init();

    bool fLast = false;
    bool fPressed = false;
    uint32_t u32ChangedAt = HAL_GetTick();
    for (;;) {
        uint8_t u8Received = 0;
        if (HAL_UART_Receive(&huart1, &u8Received, 1, 2) == HAL_OK && u8Received == 0xa5) {
            HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_13);
        }
        const uint32_t u32Now = HAL_GetTick();
        const bool fRaw = HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_0) == GPIO_PIN_RESET;
        if (fRaw != fLast) {
            fLast = fRaw;
            u32ChangedAt = u32Now;
        }
        if (fRaw != fPressed && u32Now - u32ChangedAt >= 25) {
            fPressed = fRaw;
            if (fPressed) {
                uint8_t u8Send = 0xa5;
                HAL_UART_Transmit(&huart1, &u8Send, 1, 10);
            }
        }
    }
}
