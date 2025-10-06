#include "peripheralHandler.h"
#include "fxl6408Config.h"
#include "led.h"
#include "max17048.h"
#include "uartConfig.h"
#include "configurations.h"

uint8_t isDeviceCharging = 0;
BatteryVoltagePercent_uart curBattPercent = FullCharge_uart;

#ifdef IS_LEFT_CUP
#else

uint8_t handleChargingCheck()
{
    if (!fxl6408_read_gpio(6) && isDeviceCharging) // read not charging and dev was prev charging
    {
        led(Red, Off);
        led(Green, On);
        isDeviceCharging = 0;
    }
    else if (fxl6408_read_gpio(6) && !isDeviceCharging) // read charging and dev was prev not charging
    {
        led(Red, On);
        led(Green, Off);
        isDeviceCharging = 1;
    }

    return isDeviceCharging;
}

BatteryVoltagePercent_uart getBattPercent()
{
    float battVoltage = 0;
    max17048_get_voltage(&battVoltage);

    if (battVoltage > 4.2)
    {
        return FullCharge_uart;
    }
    else if (battVoltage > 3.7)
    {
        return Percent50_uart;
    }
    else if (battVoltage > 3.4)
    {
        return Percent25_uart;
    }
    else
    {
        return PercentLowBattery_uart;
    }
}

uint8_t handleBatteryLevelCheck()
{
    BatteryVoltagePercent_uart newBattPercent = getBattPercent();
    if (curBattPercent != newBattPercent)
    {
        curBattPercent = newBattPercent;
        sendUartH2H(SendBatteryVoltage, newBattPercent);
    }

    return newBattPercent;
}
#endif
