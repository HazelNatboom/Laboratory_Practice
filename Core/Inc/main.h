#ifndef MAIN_H
#define MAIN_H

#include "init.h"
#include "it_handlers.h"

#define LED_COUNT            6U
#define MODE_1               0U
#define MODE_2               1U
#define MODE2_START_STEP_MS  500U

extern volatile uint32_t SystemTickMs;
extern volatile uint8_t  CurrentMode;
extern volatile uint8_t  ModeChangedFlag;
extern volatile uint8_t  Mode1FreqIdx;
extern volatile uint8_t  Mode2SelectedLed;
extern volatile uint8_t  Mode2FreqIdx[LED_COUNT];
extern volatile uint8_t  LedStates[LED_COUNT];

#endif /* MAIN_H */