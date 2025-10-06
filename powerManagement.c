#include "powerManagement.h"
#include "fal_logging.h"
#include "audioPeriphriels.h"
#include "dac.h"
#include "graphs.h"
#include "sfu_pmsis_runtime.h"
#include "configurations.h"
#include "resetPin.h"
#include "uartConfig.h"
#include "max17048.h"

#ifdef IS_LEFT_CUP
#include "tone_stream/tone_stream.h"
extern pi_evt_t rxRightPowerOffAckTimeout;
extern pi_evt_t rxRightPowerOffAck;
pi_evt_t watchdogTimeout;
void rxRightPowerOffAckTimeoutCallback(void *arg)
{
    pi_evt_push(&rxRightPowerOffAck);
}
#endif

void powerOffBoard()
{
    // todo have a power off nonessential function that we can call for stuff like mute
    // todo should also power off stuff like the uart line etc, but would not want that powered off in the case of mute

    #ifdef IS_LEFT_CUP
        triggerVoicePrompt(PowerOff_tone);

        sendUartH2H(PowerStatus, PowerOff); // send h2h message for board power off
    #endif

    #ifdef DENOISER
        fft_forwardCNN_Destruct(0);
        fft_inverseCNN_Destruct(0);
        model_1CNN_Destruct(0);
    #endif

    #if defined(WAKEWORD) && !defined(IS_LEFT_CUP)
        WW1CNN_Destruct(0);
        WW2CNN_Destruct(0);
        MelspecCNN_Destruct(0);
        EmbeddingCNN_Destruct(0);
    #endif

    // Stopping SAI Port Transmission and closing SAI Ports
    if( PI_OK != I2STransmissionHandler(PI_I2S_IOCTL_STOP))             { LOG_PRINT("Failed to stop I2S\n"); }
    if( PI_OK != closeSAIPorts())                                       { LOG_PRINT("Failed to close SAI Port\n"); }

    // Closing DAC
    powerOffDac(); // TODO- this is not fully working, placeholder. // can maybe fix now that i have a dac en pin?, test with a button push flip

    // Unloading and closing SFU Graph
    pi_sfu_graph_unload(getGraph(CUR_GRAPH));
    if(PI_OK != pi_sfu_graph_close(getGraph(CUR_GRAPH)))                    { LOG_PRINT("Failed to close SFU graph\n"); }

    #ifdef IS_LEFT_CUP
    #else
        // Close the max17048 battery gauge device
        max17048_close();
    #endif

    // prob wanna close the adc too?

    // Closing SFU
    pi_sfu_close();

    #ifdef IS_LEFT_CUP
        // wait for right ack that it is done turning off
        pi_evt_callback_no_irq_init(&rxRightPowerOffAckTimeout, rxRightPowerOffAckTimeoutCallback, NULL);

        pi_evt_sig_init(&rxRightPowerOffAck);
        pi_evt_push_delayed_us(&rxRightPowerOffAckTimeout, 1E6); // timeout after 1 sec

        // Wait for either actual ACK or timeout (both would send rxRightPowerOffAck, but the timeout protects against the right being in a bad state and not responding)
        pi_evt_wait(&rxRightPowerOffAck);
        pi_evt_cancel_delayed_us(&rxRightPowerOffAckTimeout); // Momentarily pause timeout event

        pi_gpio_pin_write(POWER_CTRL, 0);
    #endif
}

#ifdef IS_LEFT_CUP
void pullUpPowerCtrl()
{
    pi_gpio_pin_write(POWER_CTRL, 1);
}

void pullDownPowerCtrl()
{
    pi_gpio_pin_write(POWER_CTRL, 0);

}

void initializePowerCtrlHigh()
{
    pi_pad_function_set(POWER_CTRL,  PI_PAD_FUNC1);
    pi_gpio_pin_configure(POWER_CTRL, PI_GPIO_OUTPUT | PI_GPIO_DRIVE_STRENGTH_LOW | PI_GPIO_PULL_DOWN);
    pullUpPowerCtrl();
}

void watchdogTimeoutCallback(void *arg)
{
    // Power off the device because the callback was not turned off.
    // this is a force poweroff so we are not using the gentle powerOffBoard(), tho maybe I need to make the powerOffBoard function as a whole have a better timeout setup not just the wait for ack from right part.
    pullDownPowerCtrl();
}

void initializeWatchdog()
{
    pi_evt_callback_no_irq_init(&watchdogTimeout, watchdogTimeoutCallback, NULL);
    pi_evt_push_delayed_us(&watchdogTimeout, 60E6);  // 60s initial timeout (was 10s - too short for thread init)
}

// On first trigger we want to make the trigger wait the amount of time required to boot up the left side, but every time after should trigger after 3 seconds? and maybe add this handling to the button press loop
void watchdogCheckin(uint32_t timeTillNextCheckinReq)
{
    // printf("checkin\n");
    pi_evt_cancel_delayed_us(&watchdogTimeout); // Cancel timeout event

    pi_evt_callback_no_irq_init(&watchdogTimeout, watchdogTimeoutCallback, NULL);
    pi_evt_push_delayed_us(&watchdogTimeout, timeTillNextCheckinReq);
}

void pauseWatchdogTimeout()
{
    pi_evt_cancel_delayed_us(&watchdogTimeout);
}
#endif

void startChargingMute()
{
    prepSFUForGraphSwitch(getGraph(CUR_GRAPH), getGraph(TDM_GRAPH)); // this unloads the graph
    sendUartH2H(MuteOn, 0);

    pi_time_wait_us(10000); // let right side turn everything off before pulling it into reset state

    initResetPin();
    pi_time_wait_us(100);
    resetRightBoard();
}

void endChargingMute()
{
    rebootRightBoard();
    SFUStartNewGraph(getGraph(CUR_GRAPH), getGraph(TDM_GRAPH)); // this reloads the cur graph
}