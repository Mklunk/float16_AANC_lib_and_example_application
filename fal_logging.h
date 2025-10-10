#ifndef __FAL_LOGGING_H__
#define __FAL_LOGGING_H__

#include "pmsis.h"

// #define PRINT_MESSAGES  // Comment this out to disable printf.
#if defined(PRINT_MESSAGES)
    #define LOG_PRINT(...) printf(__VA_ARGS__)
#else
    #define LOG_PRINT(...)
#endif

typedef enum {
    PTT_TRACE = 1,
    MODE_TRACE,
    VOLUME_UP_TRACE,
    VOLUME_DOWN_TRACE,
    DMOCONNECT_TRACE,
    DMOSETGROUP_TRACE,
    DMOREADGROUP_TRACE,
    RSSI_TRACE,
    DMOSETFILTER_TRACE,
    DMOSETVOLUME_TRACE,
    DMOERROR_TRACE
} uartTraceEventID_enum;

#define LOGGING_DELAY_SEC                       (10)

#define GRAPH_ID_PREAMBLE                       "Current Graph ID: "
#define RADIO_CHANNEL_GAP9_PREAMBLE             "Current Radio Channel (GAP9): "

#define PTT_PRESSED_EVENT_PREAMBLE              "PTT Press #"
#define MODE_PRESSED_EVENT_PREAMBLE             "MODE Pressed"

#define DMOCONNECT_TRACE_EVENT_PREAMBLE         "DMOCONNECT Ack Received"
#define DMOSETGROUP_TRACE_EVENT_PREAMBLE        "DMOSETGROUP Ack Received"
#define DMOREADGROUP_TRACE_EVENT_PREAMBLE       "DMOREADGROUP Ack Received"
#define RSSI_TRACE_EVENT_PREAMBLE               "RSSI Ack Received"
#define DMOSETFILTER_TRACE_EVENT_PREAMBLE       "DMOSETFILTER Ack Received"
#define DMOSETVOLUME_TRACE_EVENT_PREAMBLE       "DMOSETVOLUME Ack Received"
#define DMOERROR_TRACE_EVENT_PREAMBLE           "DMOERROR Ack Received"

#define UART_PRINTING_SUFFIX                    "\r\n"

#define SIZE_OF_DATA                            (9)

static int numPttPressed;
extern pi_evt_t uartTraceEventTask;
extern pi_evt_t uartSetupTask;

void uartTraceEventInit();
void uartTraceEventThread(void *arg);
void addUartTraceEventToQueue(uartTraceEventID_enum traceId);

#endif // __FAL_LOGGING_H__
