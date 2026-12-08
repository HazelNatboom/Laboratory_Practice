#include "main.h"

// Время последнего принятого нажатия для каждой из 3 кнопок (для антидребезга)
static uint32_t last_btn_tick[3] = {0U, 0U, 0U};

void SysTick_Handler(void)
{
    SystemTickMs++;
}

/* Линии 5..9:
 * Кнопка 1 (PF7, EXTI7): циклическое переключение режимов 1 <-> 2
 * Кнопка 2 (PF9, EXTI9): смена частоты (Режим 1: 0.6/2.2/3 Гц; Режим 2: 0.5/1.2/2 Гц)
 */
void EXTI9_5_IRQHandler(void)
{
    if (READ_BIT(EXTI->PR, EXTI_PR_PR7) != RESET) {
        WRITE_REG(EXTI->PR, EXTI_PR_PR7);

        if ((SystemTickMs - last_btn_tick[0]) >= DELAY_BUTTON_FILTER) {
            if (READ_BIT(GPIOF->IDR, (1UL << 7)) == RESET) {
                last_btn_tick[0] = SystemTickMs;
                CurrentMode = (CurrentMode == MODE_1) ? MODE_2 : MODE_1;
                ModeChangedFlag = 1U;
            }
        }
    }

    if (READ_BIT(EXTI->PR, EXTI_PR_PR9) != RESET) {
        WRITE_REG(EXTI->PR, EXTI_PR_PR9);

        if ((SystemTickMs - last_btn_tick[1]) >= DELAY_BUTTON_FILTER) {
            if (READ_BIT(GPIOF->IDR, (1UL << 9)) == RESET) {
                last_btn_tick[1] = SystemTickMs;

                if (CurrentMode == MODE_1) {
                    Mode1FreqIdx = (uint8_t)((Mode1FreqIdx + 1U) % 3U);
                } else {
                    uint8_t idx = Mode2SelectedLed;
                    Mode2FreqIdx[idx] = (uint8_t)((Mode2FreqIdx[idx] + 1U) % 3U);
                }
            }
        }
    }
}

/* Кнопка 3 (PG1, EXTI1): выбор настраиваемого светодиода во 2-м режиме (1..6 циклично) */
void EXTI1_IRQHandler(void)
{
    if (READ_BIT(EXTI->PR, EXTI_PR_PR1) != RESET) {
        WRITE_REG(EXTI->PR, EXTI_PR_PR1);

        if ((SystemTickMs - last_btn_tick[2]) >= DELAY_BUTTON_FILTER) {
            if (READ_BIT(GPIOG->IDR, (1UL << 1)) == RESET) {
                last_btn_tick[2] = SystemTickMs;

                if (CurrentMode == MODE_2) {
                    Mode2SelectedLed = (uint8_t)((Mode2SelectedLed + 1U) % LED_COUNT);
                }
            }
        }
    }
}