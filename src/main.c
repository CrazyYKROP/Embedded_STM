#include "stm32f4xx_hal.h"
#include <stdbool.h>

#define u16LedPin GPIO_PIN_13
#define u16ButtonPin GPIO_PIN_0
#define u32DebounceMs 25U

// Required by STM32Cube HAL for HAL_Delay() and timeouts
void SysTick_Handler(void)
{
    HAL_IncTick();
}


int main(void)
{
    HAL_Init();
    __HAL_RCC_GPIOC_CLK_ENABLE();
    __HAL_RCC_GPIOA_CLK_ENABLE();
    HAL_GPIO_WritePin(GPIOC, u16LedPin, GPIO_PIN_SET);

    GPIO_InitTypeDef gpioLed = {.Pin = u16LedPin, .Mode = GPIO_MODE_OUTPUT_PP,
                                .Pull = GPIO_NOPULL, .Speed = GPIO_SPEED_FREQ_LOW};
    GPIO_InitTypeDef gpioButton = {.Pin = u16ButtonPin, .Mode = GPIO_MODE_INPUT,
                                   .Pull = GPIO_PULLUP};
    HAL_GPIO_Init(GPIOC, &gpioLed);
    HAL_GPIO_Init(GPIOA, &gpioButton);

    bool fLast = false;
    bool fPressed = false;
    uint32_t u32ChangedAt = 0;
    for (;;) {
        const uint32_t u32Now = HAL_GetTick();
        const bool fRaw = HAL_GPIO_ReadPin(GPIOA, u16ButtonPin) == GPIO_PIN_RESET;
        if (fRaw != fLast) {
            fLast = fRaw;
            u32ChangedAt = u32Now;
        }
        if (fPressed != fRaw && u32Now - u32ChangedAt >= u32DebounceMs) {
            fPressed = fRaw;
            if (fPressed) {
                HAL_GPIO_TogglePin(GPIOC, u16LedPin);
            }
        }
        __WFI();
    }
}
