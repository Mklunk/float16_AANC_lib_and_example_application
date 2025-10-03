#ifndef __BUTTON_H__
#define __BUTTON_H__

#include "pmsis.h"

#define BUTTON_0         0
#define BUTTON_1         1
#define BUTTON_2         2

typedef enum {
    BtnDown,
    BtnUp
} BtnType;

typedef enum {
    BUTTON_NOT_PRESSED,
    BUTTON_0_FUNCTION_1,
    BUTTON_0_FUNCTION_2,
    BUTTON_1_FUNCTION_1,
    BUTTON_1_FUNCTION_2,
    BUTTON_2_FUNCTION_1,
    BUTTON_2_FUNCTION_2,
    BUTTON_0_2_FUNCTION
} ButtonStatus;

typedef enum {
    DEFAULT,
    RADIO,
    SRC_SWITCH
} HeadphoneButtonState;

extern pi_evt_t btnPressNotif;
extern pi_evt_t pttPressNotif;
extern pi_evt_t pttReleaseNotif;
extern pi_evt_t pttLeftCupNotification;
extern pi_evt_t pttPressTimeout;
extern pi_evt_t btnPressTimeout;
extern pi_evt_t pttReleaseTimeout;

ButtonStatus getButtonStatus();
void configureButtonPins();
void configurePttPin();
void configureFallTrigger();
void configureRiseTrigger();
void configureLeftFallTrigger();
bool confirmRelease(int gpio);
bool confirmPress(int gpio);
void configurePttThreadNotification();
ButtonStatus determineButtonAction();
void waitTillRelease();

#endif // __BUTTON_H__
