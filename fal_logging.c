#include "fal_logging.h"
#include "uartConfig.h"
#include "configurations.h"

pi_evt_t uartTraceEventTask;
pi_evt_t uartSetupTask;

void uartTraceEventInit
(
)
{
    pi_evt_sig_init(&uartTraceEventTask);
    pi_evt_sig_init(&uartSetupTask);
    // todo: remove magic number here (maybe sizeof?)
    for (int index = 0; index < SIZE_OF_DATA; index++)
    {
        uartTraceEventTask.data[index] = 0;
    }
    numPttPressed = 0;
}

void uartTraceEventThread
(
    void *arg
)
{
    pi_evt_wait(&uartSetupTask);
    while (1)
    {
        pi_evt_wait(&uartTraceEventTask);
        for(int index = 0; index < SIZE_OF_DATA; index++)
        {
            if (uartTraceEventTask.data[index] == 0)
            {
                break;
            }
            else
            {
                switch(uartTraceEventTask.data[index])
                {
                    case PTT_TRACE:
                    {
                        numPttPressed = numPttPressed + 1;
                        char pttPressedEventCharArray[64];
                        snprintf(pttPressedEventCharArray, sizeof(pttPressedEventCharArray), "%s%u%s", PTT_PRESSED_EVENT_PREAMBLE, numPttPressed, UART_PRINTING_SUFFIX);
                        usbcLogPrint(pttPressedEventCharArray);
                        break;
                    }
                    case MODE_TRACE:
                    {
                        char modePressedEventCharArray[64];
                        snprintf(modePressedEventCharArray, sizeof(modePressedEventCharArray), "%s%s", MODE_PRESSED_EVENT_PREAMBLE, UART_PRINTING_SUFFIX);
                        usbcLogPrint(modePressedEventCharArray);
                        break;
                    }
                    case VOLUME_UP_TRACE:
                        break;
                    case VOLUME_DOWN_TRACE:
                        break;
                    case DMOCONNECT_TRACE:
                    {
                        char dmoconnectTraceEventCharArray[64];
                        snprintf(dmoconnectTraceEventCharArray, sizeof(dmoconnectTraceEventCharArray), "%s%s", DMOCONNECT_TRACE_EVENT_PREAMBLE, UART_PRINTING_SUFFIX);
                        usbcLogPrint(dmoconnectTraceEventCharArray);
                        break;
                    }
                    case DMOSETGROUP_TRACE:
                    {
                        char dmosetgroupTraceEventCharArray[64];
                        snprintf(dmosetgroupTraceEventCharArray, sizeof(dmosetgroupTraceEventCharArray), "%s%s", DMOSETGROUP_TRACE_EVENT_PREAMBLE, UART_PRINTING_SUFFIX);
                        usbcLogPrint(dmosetgroupTraceEventCharArray);
                        break;
                    }
                    case DMOREADGROUP_TRACE:
                    {
                        char dmoreadgroupTraceEventCharArray[64];
                        snprintf(dmoreadgroupTraceEventCharArray, sizeof(dmoreadgroupTraceEventCharArray), "%s%s", DMOREADGROUP_TRACE_EVENT_PREAMBLE, UART_PRINTING_SUFFIX);
                        usbcLogPrint(dmoreadgroupTraceEventCharArray);
                        break;
                    }
                    case RSSI_TRACE:
                    {
                        char rssiTraceEventCharArray[64];
                        snprintf(rssiTraceEventCharArray, sizeof(rssiTraceEventCharArray), "%s%s", RSSI_TRACE_EVENT_PREAMBLE, UART_PRINTING_SUFFIX);
                        usbcLogPrint(rssiTraceEventCharArray);
                        break;
                    }
                    case DMOSETFILTER_TRACE:
                    {
                        char dmosetfilterTraceEventCharArray[64];
                        snprintf(dmosetfilterTraceEventCharArray, sizeof(dmosetfilterTraceEventCharArray), "%s%s", DMOSETFILTER_TRACE_EVENT_PREAMBLE, UART_PRINTING_SUFFIX);
                        usbcLogPrint(dmosetfilterTraceEventCharArray);
                        break;
                    }
                    case DMOSETVOLUME_TRACE:
                    {
                        char dmosetvolumeTraceEventCharArray[64];
                        snprintf(dmosetvolumeTraceEventCharArray, sizeof(dmosetvolumeTraceEventCharArray), "%s%s", DMOSETVOLUME_TRACE_EVENT_PREAMBLE, UART_PRINTING_SUFFIX);
                        usbcLogPrint(dmosetvolumeTraceEventCharArray);
                        break;
                    }
                    case DMOERROR_TRACE:
                    {
                        char dmoerrorTraceEventCharArray[64];
                        snprintf(dmoerrorTraceEventCharArray, sizeof(dmoerrorTraceEventCharArray), "%s%s", DMOERROR_TRACE_EVENT_PREAMBLE, UART_PRINTING_SUFFIX);
                        usbcLogPrint(dmoerrorTraceEventCharArray);
                        break;
                    }
                    default:
                        break;
                }
                pi_time_wait_us(0.2E6);
                usbcLogPrint(UART_PRINTING_SUFFIX);
            }
        }
        for (int index = 0; index < SIZE_OF_DATA; index++)
        {
            uartTraceEventTask.data[index] = 0;
        }
        pi_evt_sig_init(&uartTraceEventTask);
    }
}

// todo: add a case with the array if full...
void addUartTraceEventToQueue
(
    uartTraceEventID_enum traceId
)
{
    for (int index = 0; index < SIZE_OF_DATA; index++)
    {
        if (uartTraceEventTask.data[index] == 0)
        {
            uartTraceEventTask.data[index] = traceId;
            return;
        }
    }
}
