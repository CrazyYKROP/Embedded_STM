#include "stm32f411xe.h"

// Тривалість затримки залежить від частоти ядра й оптимізації.
void delay(volatile uint32_t count)
{
    while (count--)
    {
        __asm("nop");
    }
}

int main(void)
{
    // 1. Увімкнення тактування GPIOA та GPIOC
    RCC->AHB1ENR |= (1 << 0) | (1 << 2); // GPIOAEN, GPIOCEN

    // 2. Налаштування PC13 як виходу push-pull, низька швидкість
    // MODER13 = 01 (вихід)
    GPIOC->MODER &= ~(3 << (13 * 2));
    GPIOC->MODER |= (1 << (13 * 2));
    // OTYPER13 = 0 (push-pull)
    GPIOC->OTYPER &= ~(1 << 13);
    // OSPEEDR13 = 00 (низька швидкість)
    GPIOC->OSPEEDR &= ~(3 << (13 * 2));
    // PUPDR13 = 00 (без підтягування)
    GPIOC->PUPDR &= ~(3 << (13 * 2));

    // 3. Налаштування PA0 як входу з підтягуванням (кнопка підключена до GND)
    // MODER0 = 00 (вхід)
    GPIOA->MODER &= ~(3 << (0 * 2));
    // PUPDR0 = 01 (Pull-Up)
    GPIOA->PUPDR &= ~(3 << (0 * 2));
    GPIOA->PUPDR |= (1 << (0 * 2));

    // 4. Початковий стан: світлодіод вимкнено (PC13 високий рівень)
    GPIOC->BSRR = (1 << 13);

    uint32_t delay_time = 500000;
    uint8_t last_button = 1; // стан відпускання кнопки

    while (1)
    {
        // Зчитування кнопки (з підтягуванням, при натисканні 0)
        uint8_t current_button = (GPIOA->IDR & (1 << 0)) ? 1 : 0;

        // Виявлення натискання (спадний фронт): зміна періоду
        if (last_button == 1 && current_button == 0)
        {
            // Зміна періоду, наприклад, чергування між 200000 та 1000000
            if (delay_time == 500000)
            {
                delay_time = 200000;
            }
            else
            {
                delay_time = 500000;
            }
            delay(25000); // просте антибрязкіт
        }
        last_button = current_button;

        // Перемикання світлодіода: використання BSRR для встановлення/скидання
        // Читання поточного стану ODR13 для визначення наступної дії
        if (GPIOC->ODR & (1 << 13))
        {
            // Низький рівень на PC13 вмикає світлодіод.
            GPIOC->BSRR = (1 << (13 + 16)); // скидання PC13
        }
        else
        {
            // Високий рівень на PC13 вимикає світлодіод.
            GPIOC->BSRR = (1 << 13); // встановлення PC13
        }

        delay(delay_time);
    }
}