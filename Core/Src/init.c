#include "init.h"

static void GPIO_ConfigOutput(GPIO_TypeDef *port, uint8_t pin)
{
    uint32_t shift2 = (uint32_t)pin * 2U;

    // Режим выхода (01)
    MODIFY_REG(port->MODER, (3UL << shift2), (1UL << shift2));
    // Push-Pull (0)
    CLEAR_BIT(port->OTYPER, (1UL << pin));
    // Средняя скорость (01)
    MODIFY_REG(port->OSPEEDR, (3UL << shift2), (1UL << shift2));
    // Без подтяжки (00)
    CLEAR_BIT(port->PUPDR, (3UL << shift2));
    // Исходно светодиод выключен (0 на выходе)
    WRITE_REG(port->BSRR, (1UL << (pin + 16U)));
}

static void GPIO_ConfigInputPullUp(GPIO_TypeDef *port, uint8_t pin)
{
    uint32_t shift2 = (uint32_t)pin * 2U;

    // Режим входа (00)
    CLEAR_BIT(port->MODER, (3UL << shift2));
    // Внутренняя подтяжка к +3.3В (Pull-Up = 01): кнопка замыкает пин на GND
    MODIFY_REG(port->PUPDR, (3UL << shift2), (1UL << shift2));
}

void RCC_Init(void)
{
    /* 1. Сброс RCC в исходное состояние (работа от HSI 16 МГц) */
    SET_BIT(RCC->CR, RCC_CR_HSION);
    while (READ_BIT(RCC->CR, RCC_CR_HSIRDY) == RESET);

    MODIFY_REG(RCC->CR, RCC_CR_HSITRIM, 0x80U);
    CLEAR_REG(RCC->CFGR);
    while (READ_BIT(RCC->CFGR, RCC_CFGR_SWS) != RESET);

    CLEAR_BIT(RCC->CR, RCC_CR_PLLON);
    while (READ_BIT(RCC->CR, RCC_CR_PLLRDY) != RESET);

    CLEAR_BIT(RCC->CR, RCC_CR_HSEON | RCC_CR_CSSON);
    while (READ_BIT(RCC->CR, RCC_CR_HSERDY) != RESET);
    CLEAR_BIT(RCC->CR, RCC_CR_HSEBYP);

    /* 2. Запуск HSE 8 МГц
     * На штатной Nucleo-F429ZI (MB1137) 8 МГц подаётся с ST-LINK MCO -> нужен HSEBYP.
     * Если на плате физически запаян внешний кварц X3 — закомментируй следующую строку.
     */
    SET_BIT(RCC->CR, RCC_CR_HSEBYP);
    SET_BIT(RCC->CR, RCC_CR_HSEON);
    while (READ_BIT(RCC->CR, RCC_CR_HSERDY) == RESET);
    SET_BIT(RCC->CR, RCC_CR_CSSON);

    /* 3. Включение питания регулятора Scale 1 для частоты до 180 МГц */
    SET_BIT(RCC->APB1ENR, RCC_APB1ENR_PWREN);
    (void)RCC->APB1ENR;
    MODIFY_REG(PWR->CR, PWR_CR_VOS, PWR_CR_VOS);

    /* 4. Настройка PLL: HSE (8 МГц) / PLLM(4) * PLLN(180) / PLLP(2) = 180 МГц
     * PLLQ = 8 -> 360 / 8 = 45 МГц (<= 48 МГц)
     */
    WRITE_REG(RCC->PLLCFGR,
              RCC_PLLCFGR_PLLSRC_HSE |
              (4UL   << RCC_PLLCFGR_PLLM_Pos) |
              (180UL << RCC_PLLCFGR_PLLN_Pos) |
              (0UL   << RCC_PLLCFGR_PLLP_Pos) |  // 00 -> делитель 2
              (8UL   << RCC_PLLCFGR_PLLQ_Pos));

    SET_BIT(RCC->CR, RCC_CR_PLLON);
    while (READ_BIT(RCC->CR, RCC_CR_PLLRDY) == RESET);

    /* 5. Включение Over-Drive (обязательно для STM32F429 при f > 168 МГц) */
    SET_BIT(PWR->CR, PWR_CR_ODEN);
    while (READ_BIT(PWR->CSR, PWR_CSR_ODRDY) == RESET);
    SET_BIT(PWR->CR, PWR_CR_ODSWEN);
    while (READ_BIT(PWR->CSR, PWR_CSR_ODSWRDY) == RESET);

    /* 6. Настройка задержки Flash (5 WS для 180 МГц при 3.3 В) ДО переключения на PLL */
    MODIFY_REG(FLASH->ACR, FLASH_ACR_LATENCY, FLASH_ACR_LATENCY_5WS);
    SET_BIT(FLASH->ACR, FLASH_ACR_PRFTEN | FLASH_ACR_ICEN | FLASH_ACR_DCEN);

    /* 7. Настройка предделителей шин: AHB = 180 МГц, APB1 = 45 МГц, APB2 = 90 МГц */
    MODIFY_REG(RCC->CFGR, RCC_CFGR_HPRE,  RCC_CFGR_HPRE_DIV1);
    MODIFY_REG(RCC->CFGR, RCC_CFGR_PPRE1, RCC_CFGR_PPRE1_DIV4);
    MODIFY_REG(RCC->CFGR, RCC_CFGR_PPRE2, RCC_CFGR_PPRE2_DIV2);

    /* 8. Переключение SYSCLK на выход PLL и ожидание подтверждения */
    MODIFY_REG(RCC->CFGR, RCC_CFGR_SW, RCC_CFGR_SW_PLL);
    while (READ_BIT(RCC->CFGR, RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL);
}

void GPIO_Init(void)
{
    // Тактирование портов GPIOE, GPIOF, GPIOG
    SET_BIT(RCC->AHB1ENR, RCC_AHB1ENR_GPIOEEN | RCC_AHB1ENR_GPIOFEN | RCC_AHB1ENR_GPIOGEN);
    (void)RCC->AHB1ENR;

    // Светодиоды 1..6: PE2, PE4, PE5, PE6, PE3, PF8
    GPIO_ConfigOutput(GPIOE, 2);
    GPIO_ConfigOutput(GPIOE, 4);
    GPIO_ConfigOutput(GPIOE, 5);
    GPIO_ConfigOutput(GPIOE, 6);
    GPIO_ConfigOutput(GPIOE, 3);
    GPIO_ConfigOutput(GPIOF, 8);

    // Кнопки 1..3: PF7, PF9, PG1 (внутренний Pull-Up, замыкание на GND)
    GPIO_ConfigInputPullUp(GPIOF, 7);
    GPIO_ConfigInputPullUp(GPIOF, 9);
    GPIO_ConfigInputPullUp(GPIOG, 1);
}

void EXTI_Init(void)
{
    // Тактирование SYSCFG (шина APB2)
    SET_BIT(RCC->APB2ENR, RCC_APB2ENR_SYSCFGEN);
    (void)RCC->APB2ENR;

    // Привязка линий EXTI к портам:
    // EXTI1 -> PG1 (EXTICR1 = EXTICR[0])
    // EXTI7 -> PF7 (EXTICR2 = EXTICR[1])
    // EXTI9 -> PF9 (EXTICR3 = EXTICR[2])
    MODIFY_REG(SYSCFG->EXTICR[0], SYSCFG_EXTICR1_EXTI1_Msk, SYSCFG_EXTICR1_EXTI1_PG);
    MODIFY_REG(SYSCFG->EXTICR[1], SYSCFG_EXTICR2_EXTI7_Msk, SYSCFG_EXTICR2_EXTI7_PF);
    MODIFY_REG(SYSCFG->EXTICR[2], SYSCFG_EXTICR3_EXTI9_Msk, SYSCFG_EXTICR3_EXTI9_PF);

    // Разрешаем прерывания по линиям 1, 7, 9
    SET_BIT(EXTI->IMR, EXTI_IMR_MR1 | EXTI_IMR_MR7 | EXTI_IMR_MR9);

    // При Pull-Up нажатие даёт спад (3.3В -> 0В), поэтому включаем FTSR и отключаем RTSR
    CLEAR_BIT(EXTI->RTSR, EXTI_RTSR_TR1 | EXTI_RTSR_TR7 | EXTI_RTSR_TR9);
    SET_BIT(EXTI->FTSR,   EXTI_FTSR_TR1 | EXTI_FTSR_TR7 | EXTI_FTSR_TR9);

    // Сбрасываем возможные накопленные флаги перед включением NVIC
    WRITE_REG(EXTI->PR, EXTI_PR_PR1 | EXTI_PR_PR7 | EXTI_PR_PR9);

    // Приоритеты (ниже, чем у SysTick) и разрешение векторов в NVIC
    uint32_t prio = NVIC_EncodePriority(NVIC_GetPriorityGrouping(), 1, 0);

    NVIC_SetPriority(EXTI1_IRQn, prio);
    NVIC_EnableIRQ(EXTI1_IRQn);

    NVIC_SetPriority(EXTI9_5_IRQn, prio);
    NVIC_EnableIRQ(EXTI9_5_IRQn);
}

void SysTick_Init(void)
{
    CLEAR_BIT(SysTick->CTRL, SysTick_CTRL_ENABLE_Msk);

    // 180 МГц / 180000 = 1 кГц (период 1 мс), записываем N - 1 = 179999
    MODIFY_REG(SysTick->LOAD, SysTick_LOAD_RELOAD_Msk, (179999UL << SysTick_LOAD_RELOAD_Pos));
    SysTick->VAL = 0UL;

    // Наивысший приоритет для системного счётчика времени
    NVIC_SetPriority(SysTick_IRQn, NVIC_EncodePriority(NVIC_GetPriorityGrouping(), 0, 0));

    // Источник = AHB (180 МГц), прерывание разрешено, таймер включён
    SET_BIT(SysTick->CTRL,
            SysTick_CTRL_CLKSOURCE_Msk |
            SysTick_CTRL_TICKINT_Msk |
            SysTick_CTRL_ENABLE_Msk);
}