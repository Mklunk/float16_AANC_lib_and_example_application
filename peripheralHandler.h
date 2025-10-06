#ifndef __PERIPHERAL_HANDLER_H__
#define __PERIPHERAL_HANDLER_H__

#include "pmsis.h"

pi_err_t initPeripherals();
uint8_t handleChargingCheck();
uint8_t handleBatteryLevelCheck();
uint8_t sendBootBattPercent();

#endif // __PERIPHERAL_HANDLER_H__
