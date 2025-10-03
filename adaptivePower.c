#include "pmsis.h"
#include "configurations.h"
#include "adc.h"
#include "button.h"
#include "fal_logging.h"
#include "uartConfig.h"

void rssiSampler()
{
    // Placeholder for RSSI sampling functionality
    // This function would monitor radio RSSI and manage ADC power states
    while(1)
    {
        // TODO: Implement RSSI sampling logic when radio functionality is added
        pi_time_wait_us(1E6);
    }
}

void pttAdaptiveADCRightCup()
{
    configurePttPin();

    while(1)
    {
        pi_evt_wait(&pttPressNotif);
        pi_evt_cancel_delayed_us(&pttPressTimeout); // Cancel timeout event
        if (confirmPress(BUTTON_PTT_GPIO))
        {
            configureRiseTrigger();
            sendUartH2H(RightToneTrigger, PttFirstPressed); // todo: when i really spam the button I sometimes see that I only hear the release audio and not press, so might want to look into that. Might be an issue with not having a multi buffer system for h2h uart so the 2nd rx writes over what was prev in the buffer before the code gets a chance to read it.
            // todo: potentially add a check to see if there is a race condition and already a trace event ID in data[0]...and if so placing something in data[1]... would need to iterate through in the thread to check multiple events... null otherwise?
            #ifndef IS_LEFT_CUP
            addUartTraceEventToQueue(PTT_TRACE);
            // uartTraceEventTask.data[0] = PTT_TRACE;
            pi_evt_push(&uartTraceEventTask);
            #endif

            while (1) // loop this retry until the confirm release is true
            {
                pi_evt_wait(&pttReleaseNotif);

                // todo to also protect against a forever while loop might want to add some sort of count for if the ptt has been held down for more than x seconds (but idk what to do once that is realized bc we dont want to just shut it off, what if someone really is talking for that long). but if it is in a bag and pressed down then we do want it to stop transmitting after a certian point, look into...
                if (confirmRelease(BUTTON_PTT_GPIO)) // this will check and retry for a release for a full second after trigger
                {
                    pi_evt_cancel_delayed_us(&pttReleaseTimeout); // Cancel timeout event
                    configureFallTrigger();
                    sendUartH2H(RightToneTrigger, PttReleased);
                    break;
                }
                else
                {
                    pi_evt_cancel_delayed_us(&pttPressTimeout); // Cancel timeout event
                    configureRiseTrigger(); // goes back to waiting on line 1685 for release notif
                    // LOG_PRINT("Got a release notif, but it must have been digital error, keep waiting for real release.\n");
                }
            }
        }
        else
        {
            // False alarm - re-enable the interrupt for next attempt
            LOG_PRINT("False Alarm\n");
            configureFallTrigger();
        }
    }
}

void pttAdaptiveADCLeftCup()
{
    while(1)
    {
        pi_evt_wait(&pttLeftCupNotification);
        switch(getLeftAdcState())
        {
            case ADC_SLEEP:
                sleepADC();
                pi_time_wait_us(0.1E6);
                break;
            case ADC_WAKE:
                wakeADC();
                pi_time_wait_us(0.1E6);
                break;
            // Should probably add an error state here... - Michael
            default:
                break;
        }
        // pi_time_wait_us(1E6);
        pi_evt_sig_init(&pttLeftCupNotification);
    }
}
