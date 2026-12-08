#ifndef IT_HANDLERS_H
#define IT_HANDLERS_H

#include "init.h"

#define DELAY_BUTTON_FILTER 200U  // Защита от дребезга контактов, мс

void SysTick_Handler(void);
void EXTI1_IRQHandler(void);
void EXTI9_5_IRQHandler(void);

#endif /* IT_HANDLERS_H */