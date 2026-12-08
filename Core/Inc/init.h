#ifndef INIT_H
#define INIT_H

#include "..\..\CMSIS\Devices\STM32F4xx\Inc\stm32f4xx.h"
#include "..\..\CMSIS\Devices\STM32F4xx\Inc\STM32F429xx\stm32f429xx.h"

void System_Init(void);
void RCC_Init(void);
void GPIO_Init(void);
void EXTI_Init(void);
void SysTick_Init(void);

#endif