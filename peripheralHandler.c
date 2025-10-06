#include "peripheralHandler.h"
#include "audioPeriphriels.h"
#include "configurations.h"
#include "uartConfig.h"
#include "fxl6408Config.h"
#include "resetPin.h"
#include "max17048.h"
#include "led.h"
#include "adc.h"
#include "dac.h"

#ifdef IS_LEFT_CUP
    #include "bluetooth.h"
#else
    // #include "radio.h"  // Not yet ported
    // Stub for initRadio until radio.h is ported
    static inline void initRadio(void) { LOG_PRINT("initRadio() stub\n"); }
#endif

uint8_t isDeviceCharging = 0;
BatteryVoltagePercent_uart curBattPercent = FullCharge_uart;

static void initPinsForI2C()
{
#if defined(IS_4_2_BOARD) || defined(IS_4_3_BOARD) || defined(IS_4_5_BOARD)
    pi_pad_function_set(PI_PAD_042, PI_PAD_FUNC0); // todo make this a variable!!
    pi_pad_function_set(PI_PAD_043, PI_PAD_FUNC0);

#if defined(IS_4_25_BOARD) || defined(IS_4_3_BOARD) || defined(IS_4_5_BOARD)
    pi_pad_mux_group_set(PI_PAD_041, PI_PAD_MUX_GROUP_I2C1_SCL); // Correct for IT4.3 -- Jasper
    pi_pad_mux_group_set(PI_PAD_040, PI_PAD_MUX_GROUP_I2C1_SDA);
#else
    pi_pad_mux_group_set(PI_PAD_041, PI_PAD_MUX_GROUP_I2C1_SDA);
    pi_pad_mux_group_set(PI_PAD_040, PI_PAD_MUX_GROUP_I2C1_SCL);
#endif

    pi_pad_function_set(PI_PAD_041, PI_PAD_FUNC0);
    pi_pad_function_set(PI_PAD_040, PI_PAD_FUNC0);
#endif
}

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

uint8_t sendBootBattPercent()
{
    // Only respond if MAX17048 is initialized
    if (!isMax17048Initialized())
    {
        return 0;
    }

    BatteryVoltagePercent_uart bootBattPercent = getBattPercent();
    curBattPercent = bootBattPercent;
    sendUartH2H(SendBootBatteryPercent, bootBattPercent);
    return bootBattPercent;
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

pi_err_t initPeripherals()
{
    initPinsForI2C();
    #ifdef IS_4_5_BOARD
        initFxl6408();
    #endif

    setupADC(getI2sDevice(SAI2));
    configureLEDs();

    configureDac();

    #if defined(IS_LEFT_CUP)
        btPower(BT_POWER_ON);
        pi_time_wait_us(2E5);
        startBt();
        initResetPin();
        sleepADC();
    #elif defined(IS_4_2_BOARD) || defined(IS_4_3_BOARD) || defined(IS_4_5_BOARD) // if it reaches this point then it is not a left cup, and right cups that are 4.2+ have a radio board that needs initializing.
        initRadio();

        // only need the usbc uart configured on the right side
        #if defined(IS_4_3_BOARD)
        uartConfigure(4);
        #elif defined(IS_4_5_BOARD)
        uartConfigure(3);
        #endif
        // pi_evt_push(&uartSetupTask);
    #endif

    sai_pad_init(SAI0);
    LOG_PRINT("SAI-0 Configured as an Audio Port\n");

    #ifdef IS_LEFT_CUP
    #else
        // Initialize MAX17048 fuel gauge on I2C interface
        if (max17048_init(I2C_INTERFACE))
        {
            LOG_PRINT("MAX17048 initialization failed\n");
        }
        else
        {
            LOG_PRINT("MAX17048 initialized successfully\n");
        }

        led(Red, Off);
        led(Green, On);
    #endif

    return PI_OK; // todo actually handle this
}
