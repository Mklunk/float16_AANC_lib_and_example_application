#ifndef __POWERMANAGEMENT_H__
#define __POWERMANAGEMENT_H__
#include "pmsis.h"

typedef enum {
    BATTERY_STATE_UNKNOWN = 0,
    BATTERY_STATE_CHARGING,
    BATTERY_STATE_DISCHARGING,
    BATTERY_STATE_STABLE
} BatteryState_t;

void powerOffBoard(void);
void startChargingMute(void);
void endChargingMute(void);
void pullDownPowerCtrl();
void initializePowerCtrlHigh();

void initializeWatchdog();
void watchdogCheckin(uint32_t timeTillNextCheckinReq);
void pauseWatchdogTimeout();

#endif // __POWERMANAGEMENT_H__