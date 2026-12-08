#include <stdint.h>
#include <init.h>
#include <main.h>

typedef struct {
    GPIO_TypeDef *port;
    uint8_t pin;
} LedPin_t;

// Порядок светодиодов в ряду: 1..6 (контакты 14..24 подряд)
static const LedPin_t leds[LED_COUNT] = {
    {GPIOE, 2},  // Светодиод 1 (PE2)
    {GPIOE, 4},  // Светодиод 2 (PE4)
    {GPIOE, 5},  // Светодиод 3 (PE5)
    {GPIOE, 6},  // Светодиод 4 (PE6)
    {GPIOE, 3},  // Светодиод 5 (PE3)
    {GPIOF, 8}   // Светодиод 6 (PF8)
};

// Режим 1: периоды переключения пар T = 1000 / f (0.6 Гц, 2.2 Гц, 3 Гц)
static const uint32_t mode1_periods_ms[3] = {1667U, 455U, 333U};

// Режим 2: полупериоды мерцания T/2 = 1000 / (2 * f) (0.5 Гц, 1.2 Гц, 2 Гц)
static const uint32_t mode2_half_periods_ms[3] = {1000U, 417U, 250U};

// Глобальные переменные (разделяются с it_handlers.c и видны в STMViewer)
volatile uint32_t SystemTickMs = 0U;
volatile uint8_t  CurrentMode = MODE_1;
volatile uint8_t  ModeChangedFlag = 1U;
volatile uint8_t  Mode1FreqIdx = 0U;
volatile uint8_t  Mode2SelectedLed = 0U;
volatile uint8_t  Mode2FreqIdx[LED_COUNT] = {0U, 0U, 0U, 0U, 0U, 0U};
volatile uint8_t  LedStates[LED_COUNT] = {0U, 0U, 0U, 0U, 0U, 0U};

static inline void LED_On(uint8_t idx)
{
    WRITE_REG(leds[idx].port->BSRR, (1UL << leds[idx].pin));
    LedStates[idx] = 1U;
}

static inline void LED_Off(uint8_t idx)
{
    WRITE_REG(leds[idx].port->BSRR, (1UL << (leds[idx].pin + 16U)));
    LedStates[idx] = 0U;
}

static void LED_AllOff(void)
{
    for (uint8_t i = 0U; i < LED_COUNT; i++) {
        LED_Off(i);
    }
}

static void Mode1_ApplyStep(uint8_t step)
{
    switch (step) {
        case 0: // Вкл 1-й и 6-й
            LED_On(0);
            LED_On(5);
            break;
        case 1: // Вкл 2-й и 5-й
            LED_On(1);
            LED_On(4);
            break;
        case 2: // Вкл 3-й и 4-й (горят все 6)
            LED_On(2);
            LED_On(3);
            break;
        case 3: // Выкл в обратном порядке: 3-й и 4-й
            LED_Off(2);
            LED_Off(3);
            break;
        case 4: // Выкл 2-й и 5-й
            LED_Off(1);
            LED_Off(4);
            break;
        case 5: // Выкл 1-й и 6-й (все погашены)
            LED_Off(0);
            LED_Off(5);
            break;
        default:
            LED_AllOff();
            break;
    }
}

int main(void)
{
    RCC_Init();
    GPIO_Init();
    EXTI_Init();
    SysTick_Init();

    uint8_t  active_mode = MODE_1;
    uint8_t  mode1_step = 0U;
    uint32_t mode1_last_ms = 0U;

    uint8_t  mode2_enabled_count = 0U;
    uint32_t mode2_start_last_ms = 0U;
    uint32_t mode2_led_last_ms[LED_COUNT] = {0U};

    while (1) {
        uint32_t now = SystemTickMs;

        // Инициализация состояния при первом запуске или смене режима кнопкой 1
        if (ModeChangedFlag) {
            ModeChangedFlag = 0U;
            active_mode = CurrentMode;
            LED_AllOff();

            if (active_mode == MODE_1) {
                mode1_step = 0U;
                Mode1_ApplyStep(mode1_step);
                mode1_step = 1U;
                mode1_last_ms = now;
            } else {
                // Режим 2: сразу включаем 1-й светодиод, остальные подключатся по одному
                mode2_enabled_count = 1U;
                LED_On(0);
                mode2_led_last_ms[0] = now;
                mode2_start_last_ms = now;
            }
        }

        if (active_mode == MODE_1) {
            uint32_t period = mode1_periods_ms[Mode1FreqIdx];
            if ((now - mode1_last_ms) >= period) {
                mode1_last_ms = now;
                Mode1_ApplyStep(mode1_step);
                mode1_step = (uint8_t)((mode1_step + 1U) % 6U);
            }
        } else {
            // Поочерёдное включение светодиодов 1 -> 2 -> 3 -> 4 -> 5 -> 6
            if (mode2_enabled_count < LED_COUNT) {
                if ((now - mode2_start_last_ms) >= MODE2_START_STEP_MS) {
                    mode2_start_last_ms = now;
                    uint8_t idx = mode2_enabled_count;
                    LED_On(idx);
                    mode2_led_last_ms[idx] = now;
                    mode2_enabled_count++;
                }
            }

            // Независимое мерцание каждого уже включённого светодиода со своей частотой
            for (uint8_t i = 0U; i < mode2_enabled_count; i++) {
                uint32_t half_period = mode2_half_periods_ms[Mode2FreqIdx[i]];
                if ((now - mode2_led_last_ms[i]) >= half_period) {
                    mode2_led_last_ms[i] = now;
                    if (LedStates[i]) {
                        LED_Off(i);
                    } else {
                        LED_On(i);
                    }
                }
            }
        }
    }
}