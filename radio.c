#include "radio.h"
#include "uartConfig.h"
#include "fal_logging.h"
#include "fxl6408Config.h"
#include "configurations.h"

#include <math.h>

pi_evt_t radioRssiSamplingChannelSelectEnable;
static pi_evt_t radioBoot_evt;

int curRadioChannel = 1;
volatile uint16_t currentRssiValue = 0;


#ifndef IS_LEFT_CUP // right cup only
typedef enum {
    Idle,
    Connect,
    GroupSet,
    GroupGet,
    SignalCheck,
    FilterSet,
    VolSet,
    DutyCycleSet
} RadioCmd;

// Define an enum for channel indices
typedef enum {
    FRS_CHANNEL_0, // not a real channel
    FRS_CHANNEL_1,
    FRS_CHANNEL_2,
    FRS_CHANNEL_3,
    FRS_CHANNEL_4,
    FRS_CHANNEL_5,
    FRS_CHANNEL_6,
    FRS_CHANNEL_7,
    FRS_CHANNEL_8,
    FRS_CHANNEL_9,
    FRS_CHANNEL_10,
    FRS_CHANNEL_11,
    FRS_CHANNEL_12,
    FRS_CHANNEL_13,
    FRS_CHANNEL_14,
    FRS_CHANNEL_15,
    FRS_CHANNEL_16,
    FRS_CHANNEL_17,
    FRS_CHANNEL_18,
    FRS_CHANNEL_19,
    FRS_CHANNEL_20,
    FRS_CHANNEL_21,
    FRS_CHANNEL_22,
    FRS_CHANNEL_23,
    FRS_CHANNEL_24,
    FRS_CHANNEL_25,
    FRS_CHANNEL_26,
    FRS_CHANNEL_27,
    FRS_CHANNEL_28,
    FRS_CHANNEL_29,
    FRS_CHANNEL_30,
    FRS_CHANNEL_31,
    FRS_CHANNEL_32,
    FRS_CHANNEL_33,
    FRS_CHANNEL_34,
    FRS_CHANNEL_35,
    FRS_CHANNEL_36,
    FRS_CHANNEL_37,
    FRS_CHANNEL_38,
    FRS_CHANNEL_39,
    FRS_CHANNEL_40,
    FRS_CHANNEL_41,
    FRS_CHANNEL_42,
    FRS_CHANNEL_43,
    FRS_CHANNEL_44,
    FRS_CHANNEL_45,
    FRS_CHANNEL_46,
    FRS_CHANNEL_47,
    FRS_CHANNEL_48,
    FRS_CHANNEL_49,
    FRS_CHANNEL_50,
    FRS_CHANNEL_51,
    FRS_CHANNEL_52,
    FRS_CHANNEL_53,
    FRS_CHANNEL_54,
    FRS_CHANNEL_55,
    FRS_CHANNEL_56,
    FRS_CHANNEL_57,
    FRS_CHANNEL_58,
    FRS_CHANNEL_59,
    FRS_CHANNEL_60,
    FRS_CHANNEL_61,
    FRS_CHANNEL_62,
    FRS_CHANNEL_63,
    FRS_CHANNEL_64,
    FRS_CHANNEL_65,
    FRS_CHANNEL_66,
    FRS_CHANNEL_67,
    FRS_CHANNEL_68,
    FRS_CHANNEL_69,
    FRS_CHANNEL_70,
    FRS_CHANNEL_71,
    FRS_CHANNEL_72,
    FRS_CHANNEL_73,
    FRS_CHANNEL_74,
    FRS_CHANNEL_75,
    FRS_CHANNEL_76,
    FRS_CHANNEL_77,
    FRS_CHANNEL_78,
    FRS_CHANNEL_79,
    FRS_CHANNEL_80,
    FRS_CHANNEL_81,
    FRS_CHANNEL_82,
    FRS_CHANNEL_83,
    FRS_CHANNEL_84,
    FRS_CHANNEL_85,
    FRS_CHANNEL_86,
    FRS_CHANNEL_87,
    FRS_CHANNEL_88,
    FRS_CHANNEL_89,
    FRS_CHANNEL_90,
    FRS_CHANNEL_91,
    FRS_CHANNEL_92,
    FRS_CHANNEL_93,
    FRS_CHANNEL_94,
    FRS_CHANNEL_95,
    FRS_CHANNEL_96,
    FRS_CHANNEL_97,
    FRS_CHANNEL_98,
    FRS_CHANNEL_99,
    FRS_CHANNEL_100,
    FRS_CHANNEL_101,
    FRS_CHANNEL_102,
    FRS_CHANNEL_103,
    FRS_CHANNEL_104,
    FRS_CHANNEL_105,
    FRS_CHANNEL_106,
    FRS_CHANNEL_107,
    FRS_CHANNEL_108,
    FRS_CHANNEL_109,
    FRS_CHANNEL_110,
    FRS_CHANNEL_111,
    FRS_CHANNEL_112,
    FRS_CHANNEL_113,
    FRS_CHANNEL_114,
    FRS_CHANNEL_115,
    FRS_CHANNEL_116,
    FRS_CHANNEL_117,
    FRS_CHANNEL_118,
    FRS_CHANNEL_119,
    FRS_CHANNEL_120,
    FRS_CHANNEL_COUNT
} frs_channel_t;

// Define the frequencies as a const array since C doesn't support float enums directly
static const float frs_frequencies[FRS_CHANNEL_COUNT] = {
    0,          // Not a real channel
    462.5625f,  // Channel 1
    462.5875f,  // Channel 2
    462.6125f,  // Channel 3
    462.6375f,  // Channel 4
    462.6625f,  // Channel 5
    462.6875f,  // Channel 6
    462.7125f,  // Channel 7
    467.5625f,  // Channel 8
    467.5875f,  // Channel 9
    467.6125f,  // Channel 10
    467.6375f,  // Channel 11
    467.6625f,  // Channel 12
    467.6875f,  // Channel 13
    467.7125f,  // Channel 14
    462.5500f,  // Channel 15
    462.5750f,  // Channel 16
    462.6000f,  // Channel 17
    462.6250f,  // Channel 18
    462.6500f,  // Channel 19
    462.6750f,  // Channel 20
    462.7000f,  // Channel 21
    462.7250f   // Channel 22

};

typedef struct {
    uint8_t activeSignal;
} RadioScanStats;

#define MAX_LINE_LENGTH 255

static PI_L2 char radioRxChar[1] = {0};
static PI_L2 char radioRxRssiString[8] = {0};
static PI_L2 char radioRxLine[MAX_LINE_LENGTH];
static PI_L2 char radioRxLinesBuffer[5][MAX_LINE_LENGTH];

static uint8_t radioLineIdx = 0;
static uint8_t radioBufferIdx = 0;

uint8_t confirmedChannel = 0;
pi_evt_t checkRadioSignal;

static struct pi_device radioUart2;

static pi_evt_t radioWaitRxEvt, radioWaitTxEvt;
pi_evt_t getRadioStats;
#define RADIO_STATS_CALLBACK_WAIT_TIME      (10E6)

static RadioCmd radioCmd = Idle;
static int radioAck = 0;
static int startCollectingRxLine = 0; // not sure if we want to reset this after every message, will depend on if all messages start w a '+'

atomic_int radioChannelQueryStatus = 1;

void setRadioChannelQueryStatus(int value)
{
    atomic_store(&radioChannelQueryStatus, value);
}

int getRadioChannelQueryStatus()
{
    return atomic_load(&radioChannelQueryStatus);
}


char dmosetgroupString[RADIO_CHANNELS_STRING_SIZE];

// Function to find channel number from frequency
int find_channel_from_frequency(float frequency) {
    const float EPSILON = 0.001f; // Small tolerance for float comparison

    for (int i = 1; i < FRS_CHANNEL_COUNT; i++) { // Start from 1 to skip index 0
        if (fabs(frequency - frs_frequencies[i]) < EPSILON) {
            return i; // Return channel number (1-22)
        }
    }
    return 0; // Return 0 if no match found
}

// Manual float parsing function (no standard library dependency)
float parse_float_from_string(const char *str) {
    float result = 0.0f;
    float decimal_place = 0.1f;
    int decimal_started = 0;
    int i = 0;

    // Parse integer part and decimal part
    while (str[i] != '\0' && str[i] != ',') {
        if (str[i] == '.') {
            decimal_started = 1;
        } else if (str[i] >= '0' && str[i] <= '9') {
            if (decimal_started) {
                result += (str[i] - '0') * decimal_place;
                decimal_place *= 0.1f;
            } else {
                result = result * 10.0f + (str[i] - '0');
            }
        }
        i++;
    }

    return result;
}

void parseRadioRx(char *line)
{
    if(radioCmd == Connect && strncmp(line, "+DMOCONNECT:0", 13) == 0)
    {
        LOG_PRINT("%s\n", line);
        uartTraceEventTask.data[0] = DMOCONNECT_TRACE;
        pi_evt_push(&uartTraceEventTask);
        radioAck = 1; return;
    }
    else if(radioCmd == GroupSet && strncmp(line, "+DMOSETGROUP:0", 14) == 0)
    {
        LOG_PRINT("%s\n", line);
        radioAck = 1;
        // memset(dmosetgroupString, ' ', RADIO_CHANNELS_STRING_SIZE);
        // strncpy(dmosetgroupString, (line + 14), (RADIO_CHANNELS_STRING_SIZE - 2));
        // dmosetgroupString[RADIO_CHANNELS_STRING_SIZE - 2] = '\r';
        // dmosetgroupString[RADIO_CHANNELS_STRING_SIZE - 1] = '\n';
        // addUartTraceEventToQueue(DMOSETGROUP_TRACE);
        // uartTraceEventTask.data[0] = DMOSETGROUP_TRACE;
        // pi_evt_push(&uartTraceEventTask);
        return;
    }
    else if(radioCmd == GroupGet && strncmp(line, "+DMOREADGROUP:", 14) == 0)
    {
        char *data = line + 16; // Get the data part
        LOG_PRINT("%s\n", line);
        // LOG_PRINT("%s\n", data);

        // Parse the frequency (first value before comma)
        float frequency = parse_float_from_string(data);
        confirmedChannel = find_channel_from_frequency(frequency);

        uartTraceEventTask.data[0] = DMOREADGROUP_TRACE;
        pi_evt_push(&uartTraceEventTask);
        radioAck = 1;
        return;
    }
    else if(radioCmd == DutyCycleSet && strncmp(line, "+DMOSETLDC:", 11) == 0)
    {
        LOG_PRINT("%s\n", line);
        // todo: make this a trace event... don't directly call Log Print
        // usbcLogPrint(line);
        radioAck = 1;   return;
    }
    else if(radioCmd == SignalCheck && strncmp(line, "RSSI=", 5) == 0)
    {
        currentRssiValue = 0;
        const char *s = &line[5];
        while (*s >= '0' && *s <= '9')
        {
            currentRssiValue = currentRssiValue * 10 + (*s - '0');
            s++;
        }
        uartTraceEventTask.data[0] = RSSI_TRACE;
        pi_evt_push(&uartTraceEventTask);
        radioAck = 1;   return;
    }
    else if(radioCmd == FilterSet && strncmp(line, "+DMOSETFILTER:", 14) == 0)
    {
        // LOG_PRINT("%s\n", line);
        uartTraceEventTask.data[0] = DMOSETFILTER_TRACE;
        pi_evt_push(&uartTraceEventTask);
        radioAck = 1;   return;
    }
    else if(radioCmd == VolSet && strncmp(line, "+DMOSETVOLUME:", 14) == 0)
    {
        LOG_PRINT("%s\n", line);
        uartTraceEventTask.data[0] = DMOSETVOLUME_TRACE;
        pi_evt_push(&uartTraceEventTask);
        radioAck = 1;   return;
    }
    else if(strncmp(line, "+DMOERROR", 9) == 0){
        LOG_PRINT("Error case: %s\n", line);
        uartTraceEventTask.data[0] = DMOERROR_TRACE;
        pi_evt_push(&uartTraceEventTask);
        radioAck = -1;
        return;}
    else {   LOG_PRINT("%s\n", line);       return;}
}

void radioRxCallback(void *arg)
{
    if (radioRxChar[0] == '+')
    {
        startCollectingRxLine = 1;
        radioRxLine[radioLineIdx] = radioRxChar[0];
        radioLineIdx++;
        pi_uart_read_async(&radioUart2, radioRxChar, 1, &radioWaitRxEvt);
    }
    else
    {
        if (startCollectingRxLine)
        {
            if (radioRxChar[0] == '\n')
            {
                for(uint8_t i = 0; i < radioLineIdx-1; i++)
                    radioRxLinesBuffer[radioBufferIdx][i] = radioRxLine[i];
                radioRxLinesBuffer[radioBufferIdx][radioLineIdx-1] = '\0';
                parseRadioRx(radioRxLinesBuffer[radioBufferIdx]);
                radioLineIdx = 0;
                if (radioBufferIdx < 5){
                    radioBufferIdx++;}
                else
                    radioBufferIdx = 0;
            }
            else
            {
                radioRxLine[radioLineIdx] = radioRxChar[0];
                radioLineIdx++;
            }
        }

        pi_uart_read_async(&radioUart2, radioRxChar, 1, &radioWaitRxEvt);
    }
}

void radioTxCallback(void *arg)
{
    return;
}

uint8_t sendRadioChannelReq(char * buffer, size_t buffer_size, RadioCmd cmd)
{
    uint8_t cpt = 0;
    radioCmd = cmd;

    while(radioAck != 1)
    {
        if(cpt > 10)
        {
            break;
        }
        else
        {
            if (radioAck == -1 && cpt < 10)
            {
                pi_time_wait_us(1E6); // give the radio some extra time if in error state
                cpt = 11; // only one more retry after an error message.
            }
            else
            {
                cpt++;
            }
            pi_uart_write_async(&radioUart2, buffer, buffer_size, &radioWaitTxEvt);
            pi_time_wait_us(150000);
        }
    }

    uint8_t ret = 0;
    if (radioAck == -1) // finished retries and still rx dmoError from radio
    {
        ret = CHANNEL_GET_ERR;
    }
    else if (radioAck == 0) // finished retries and no response from radio
    {
        ret = NO_RADIO_RESPONSE_GET;
    }
    else // got ack
    {
        ret = confirmedChannel;
    }

    radioAck = 0;
    radioCmd = Idle;
    return ret;
}

uint8_t requestCurRadioChannel()
{
    return sendRadioChannelReq("AT+DMOREADGROUP\r\n", 17, GroupGet);
}

void radioStatsCallback()
{
        // char graphIDCharArray[64];
        // snprintf(graphIDCharArray, sizeof(graphIDCharArray), "%s%d%s", GRAPH_ID_PREAMBLE, getCurGraphNum, UART_PRINTING_SUFFIX);
        // usbcLogPrint(graphIDCharArray);

        // pi_time_wait_us(0.2E6);

        if (getRadioChannelQueryStatus())
        {
            uint8_t actualRadioChannel = requestCurRadioChannel();

            if (curRadioChannel != actualRadioChannel && curRadioChannel != 8 && curRadioChannel != 9)
            {
                usbcLogPrint("Err wrong channel\r\n");
                sendUartH2H(RadioChannel, curRadioChannel);
            }

            char radioChannelGap9CharArray[67];
            snprintf(radioChannelGap9CharArray, sizeof(radioChannelGap9CharArray), "%s%u %u%s", RADIO_CHANNEL_GAP9_PREAMBLE, actualRadioChannel, curRadioChannel, UART_PRINTING_SUFFIX);
            usbcLogPrint(radioChannelGap9CharArray);
        }

        pi_evt_callback_no_irq_init(&getRadioStats, radioStatsCallback, NULL); // in the future when we have rssi in here too can put the counter for if we should query channel as the arg here!
        pi_evt_push_delayed_us(&getRadioStats, RADIO_STATS_CALLBACK_WAIT_TIME);
}

uint8_t initRadioUart(void)
{
    pi_pad_mux_group_set(UART2_RX, PI_PAD_MUX_GROUP_UART2_RX);
    pi_pad_mux_group_set(UART2_TX, PI_PAD_MUX_GROUP_UART2_TX);
    pi_pad_function_set(UART2_RX, PI_PAD_FUNC0);
    pi_pad_function_set(UART2_TX, PI_PAD_FUNC0);

	struct pi_uart_conf uart2Config;
	pi_uart_conf_init(&uart2Config);
	uart2Config.enable_tx = 1;
	uart2Config.enable_rx = 1;
    uart2Config.use_ctrl_flow = 0;
	uart2Config.uart_id = 2;
	uart2Config.word_size = PI_UART_WORD_SIZE_8_BITS;
	uart2Config.baudrate_bps = 9600;
	pi_open_from_conf(&radioUart2, &uart2Config);

	// Trying to open the uart device
	if (pi_uart_open(&radioUart2))
	{
		return -1;
	}

    pi_evt_callback_irq_init(&radioWaitTxEvt, radioTxCallback,NULL);
    pi_evt_callback_irq_init(&radioWaitRxEvt, radioRxCallback,NULL);

    pi_uart_read_async(&radioUart2, radioRxChar, 1, &radioWaitRxEvt);
    return 0;
}

uint8_t sendRadioCmdAck(char * buffer, size_t buffer_size, RadioCmd cmd)
{
    uint8_t cpt = 0;
    radioCmd = cmd;

    while(radioAck != 1)
    {
        if(cpt > 10)
        {
            break;
        }
        else
        {
            if (radioAck == -1 && cpt < 10)
            {
                pi_time_wait_us(1E6); // give the radio some extra time if in error state
                cpt = 11; // only one more retry after an error message.
            }
            else
            {
                cpt++;
            }
            pi_uart_write_async(&radioUart2, buffer, buffer_size, &radioWaitTxEvt);
            pi_time_wait_us(150000);
        }
    }

    uint8_t ret = 0;
    if (radioAck == -1) // finished retries and still rx dmoError from radio
    {
        ret = CHANNEL_SET_ERR;
    }
    else if (radioAck == 0) // finished retries and no response from radio
    {
        ret = NO_RADIO_RESPONSE_SET;
    }
    else // got ack
    {
        ret = 1;
    }

    radioAck = 0;
    radioCmd = Idle;
    return ret;
}

void setRadioLowPowerMode(uint8_t enable, uint16_t sleepTime)
{
    int cmdLen = 18;
    char lowPowerModeCmd[cmdLen+1];
    snprintf(lowPowerModeCmd, cmdLen+1, "AT+SETLDC=%u,%04d\r\n", enable, sleepTime);
    sendRadioCmdAck(lowPowerModeCmd, cmdLen, DutyCycleSet);
}

uint8_t setRadioChannel(int channelNum)
{
    char channelCmd[49]; // Adjust size as needed
    int cmdLen = 48;

    float privCode = (float)channelNum / 22;
    int freqNum = (channelNum % 22);
    if (freqNum == 0)
    {
        freqNum = 22;
    }

    LOG_PRINT("input channel: %d privCode: %f freqNum %d\n", channelNum, privCode, freqNum);

    if (channelNum < 7)
    {
        if (privCode <= 1)
        {
            LOG_PRINT("one\n");
            snprintf(channelCmd, cmdLen+1, "AT+DMOSETGROUP=0,%.4f,%.4f,0001,3,0001\r\n", frs_frequencies[freqNum], frs_frequencies[freqNum]);
        }
        else if (privCode <= 2) // add privacy code 0002.
        {
            snprintf(channelCmd, cmdLen+1, "AT+DMOSETGROUP=0,%.4f,%.4f,0002,3,0002\r\n", frs_frequencies[freqNum], frs_frequencies[freqNum]);
        }
        else if (privCode <= 3) // add privacy code 0004.
        {
            snprintf(channelCmd, cmdLen+1, "AT+DMOSETGROUP=0,%.4f,%.4f,0004,3,0004\r\n", frs_frequencies[freqNum], frs_frequencies[freqNum]);
        }
        else if (privCode <= 4) // add privacy code 0006.
        {
            snprintf(channelCmd, cmdLen+1, "AT+DMOSETGROUP=0,%.4f,%.4f,0006,3,0006\r\n", frs_frequencies[freqNum], frs_frequencies[freqNum]);
        }
        else if (privCode <= 5) // add privacy code 0008.
        {
            snprintf(channelCmd, cmdLen+1, "AT+DMOSETGROUP=0,%.4f,%.4f,0008,3,0008\r\n", frs_frequencies[freqNum], frs_frequencies[freqNum]);
        }
    }
    else if (channelNum == 7)
    {
        snprintf(channelCmd, cmdLen+1, "AT+DMOSETGROUP=0,%.4f,%.4f,0001,3,0001\r\n", frs_frequencies[7], frs_frequencies[7]);
    }
    else if (channelNum == 8)
    {
        snprintf(channelCmd, cmdLen+1, "AT+DMOSETGROUP=0,%.4f,%.4f,0000,3,0001\r\n", frs_frequencies[7], frs_frequencies[7]);
    }
    else if (channelNum == 9)
    {
        snprintf(channelCmd, cmdLen+1, "AT+DMOSETGROUP=0,%.4f,%.4f,0001,3,0000\r\n", frs_frequencies[7], frs_frequencies[7]);
    }
    else if (channelNum == 10)
    {
        snprintf(channelCmd, cmdLen+1, "AT+DMOSETGROUP=0,%.4f,%.4f,0000,3,0000\r\n", frs_frequencies[3], frs_frequencies[3]);
    }
    else
    {
        LOG_PRINT("Error, invalid channel.\n");
        return 0;
    }

    uint8_t ret = 0;
    if (radioAck == -1) // finished retries and still rx dmoError from radio
    {
        ret = CHANNEL_SET_ERR;
    }
    else if (radioAck == 0) // finished retries and no response from radio
    {
        ret = NO_RADIO_RESPONSE_SET;
    }
    else // got ack
    {
        ret = 1;
    }
    uint8_t channelSetReturn = sendRadioCmdAck(channelCmd, cmdLen, GroupSet);

    if (channelSetReturn == 1)
    {
        return requestCurRadioChannel();
    }
    else
    {
        return channelSetReturn;
    }
}

uint16_t changeRadioChannel(int channelNum)
{
    // Pausing rssi sampling while radio channel is set
    radioChannelSelectEvtHandler(FAL_EVT_ARM); // todo, do this via radio stat query cb instead
    setRadioChannelQueryStatus(0);
    pi_time_wait_us(0.3E6); // todo need to not have this be a wait


    uint8_t radioChannelSetResp = setRadioChannel(channelNum);
    switch (radioChannelSetResp)
    {
        case NO_RADIO_RESPONSE_SET:
            usbcLogPrint("No resp set\r\n");
            break;
        case NO_RADIO_RESPONSE_GET:
            usbcLogPrint("No resp get\r\n");
            break;
        case CHANNEL_SET_ERR:
            usbcLogPrint("dmoErr set\r\n");
            break;
        case CHANNEL_GET_ERR:
            usbcLogPrint("dmoErr get\r\n");
            break;
        case CHANNEL_SET_1:
            usbcLogPrint("set 1\r\n");
            break;
        case CHANNEL_SET_2:
            usbcLogPrint("set 2\r\n");
            break;
        case CHANNEL_SET_3:
            usbcLogPrint("set 3\r\n");
            break;
        case CHANNEL_SET_4:
            usbcLogPrint("set 4\r\n");
            break;
        case CHANNEL_SET_5:
            usbcLogPrint("set 5\r\n");
            break;
        case CHANNEL_SET_6:
            usbcLogPrint("set 6\r\n");
            break;
        case CHANNEL_SET_7:
            // todo should add a check of the prev value to this to make sure it is indeed changed?
            if (channelNum == 8)
            {
                radioChannelSetResp = CHANNEL_SET_8;
                usbcLogPrint("set 8\r\n");
                break;
            }
            else if (channelNum == 9)
            {
                radioChannelSetResp = CHANNEL_SET_9;
                usbcLogPrint("set 9\r\n");
                break;
            }
            else
            {
                usbcLogPrint("set 7\r\n");
                break;
            }
        default:
            usbcLogPrint("err unexpected val\r\n");
            break;
    }

    if (radioChannelSetResp == channelNum)
    {
        setCurRadioChannel(radioChannelSetResp);
    }
    else if (radioChannelSetResp <= CHANNEL_SET_9)
    {
        // something went wrong and the command isn't what was expected
        usbcLogPrint("ch missmatch\r\n");
    }

    uint16_t curChan = getCurRadioChannel();
    sendUartH2H(RadioChannel, curChan);

    pi_time_wait_us(0.3E6); // todo, rm
    setRadioChannelQueryStatus(1);

    radioChannelSelectEvtHandler(FAL_EVT_UNBLOCK); // todo, do this via radio stat query cb instead

    return curChan;
}

void setRadioVolume(uint8_t radioVolume)
{
    //! TO DO: Turn back on radio volume commands (breaking of right cup (on cup to cup basis))
    switch(radioVolume)
    {
        case 1:
            // sendRadioCmdAck("AT+DMOSETVOLUME=1\r\n", 19, VolSet);
            break;
        case 2:
            // sendRadioCmdAck("AT+DMOSETVOLUME=2\r\n", 19, VolSet);
            break;
        case 3:
            // sendRadioCmdAck("AT+DMOSETVOLUME=3\r\n", 19, VolSet);
            break;
        case 4:
            // sendRadioCmdAck("AT+DMOSETVOLUME=4\r\n", 19, VolSet);
            break;
        case 5:
            // sendRadioCmdAck("AT+DMOSETVOLUME=5\r\n", 19, VolSet);
            break;
        case 6:
            // sendRadioCmdAck("AT+DMOSETVOLUME=6\r\n", 19, VolSet);
            break;
        case 7:
            // sendRadioCmdAck("AT+DMOSETVOLUME=7\r\n", 19, VolSet);
            break;
        case 8:
            // sendRadioCmdAck("AT+DMOSETVOLUME=8\r\n", 19, VolSet);
            break;
    }

}

void checkRadioSignalCallback() // maybe not call this a callback? .. but it kinda is so idk
{
    // uint8_t* activeSignal = (uint8_t*)arg; // not using this yet
    // printf("radio cb\n");
    // sendRadioCmdAck("S+462.5625\r\n", 12, SignalCheck);
    // pi_evt_callback_irq_init(&radioWaitRxEvt, radioRxCallback, NULL);
    // sendRadioCmdAck("RSSI?\r\n", 7, SignalCheck);
    // pi_uart_read(&radioUart2, radioRxRssiString, 8);
    // pi_uart_read_async(&radioUart2, radioRxChar, 1, &radioWaitRxEvt);
    // setRadioChanne(l(FRS_CHANNEL_1);
    // sendRadioCmdAck"AT+SETFILTER=0,0,0\r\n", 20, FilterSet);

    // // Initialize timeout event with callback
    // pi_evt_callback_no_irq_init(&checkRadioSignal, checkRadioSignalCallback, NULL);
    // pi_evt_push_delayed_us(&checkRadioSignal, 4000000); // timeout after 3 secs (I think thats what this number is)

}

void requestRSSI()
{
    sendRadioCmdAck("RSSI?\r\n", 7, SignalCheck);
}

void radioPowerOff()
{
    #if defined(IS_4_3_BOARD)
        pi_gpio_pin_write(RADIO_SLEEP, 0);

        pi_pad_function_set(RADIO_SLEEP, PI_PAD_FUNC1); // todo - don't think the function needs to be reset...
        pi_gpio_flags_e pdLow = PI_GPIO_OUTPUT | PI_GPIO_DRIVE_STRENGTH_HIGH | PI_GPIO_PULL_DOWN;
        pi_gpio_pin_configure(RADIO_SLEEP, pdLow);
    #elif defined(IS_4_5_BOARD)
        setFxl6408PinState(RADIO_PD_expandGpio, FXL6408_GPIO_OUTPUT_STATE_LOW); // Pull Radio PD low to sleep radio
    #endif
}

void initRadio()
{
    pi_uart_close(&radioUart2);

    pi_pad_function_set(UART2_TX, PI_PAD_FUNC1);
    pi_gpio_pin_configure(UART2_TX,      PI_GPIO_PULL_DOWN | PI_GPIO_DRIVE_STRENGTH_HIGH | PI_GPIO_OUTPUT);

    radioPowerOff();
    pi_time_wait_us(1500);

    #if defined(IS_4_3_BOARD)
        pi_gpio_pin_configure(RADIO_SLEEP,      PI_GPIO_PULL_UP | PI_GPIO_DRIVE_STRENGTH_HIGH | PI_GPIO_OUTPUT); // Pull Down to put the radio to sleep, Pull Up to wake it up.
        pi_gpio_pin_write(RADIO_SLEEP, 1);

        pi_pad_function_set(RADIO_POWER_LEVEL, PI_PAD_FUNC1); //Alt func 1 = GPIO89
        pi_gpio_pin_configure(RADIO_POWER_LEVEL,      PI_GPIO_PULL_DOWN | PI_GPIO_OUTPUT); // no pull for high power, pull down for low power.

        pi_pad_function_set(PTT_ROUTING_SELECT, PI_PAD_FUNC1); //Alt func 1 = GPIO9
        pi_gpio_pin_configure(PTT_ROUTING_SELECT,      PI_GPIO_PULL_DOWN | PI_GPIO_INPUT); // Pull down for internal routing, pull up for external routing. Only needed if you want to control a external radio.
    #elif defined(IS_4_5_BOARD)
        setFxl6408PinState(RADIO_PD_expandGpio, FXL6408_GPIO_OUTPUT_STATE_HIGH); // Pull Radio PD high to wake up radio (down to sleep)
        // Power level set in hardware to low
        setFxl6408PinState(PTT_SEL_expandGpio, FXL6408_GPIO_OUTPUT_STATE_LOW); // Pull PTT Select set low to point to internal radio (high = external radio)
    #endif

    pi_pad_function_set(BUTTON_PTT_GPIO, PI_PAD_FUNC1); //Alt func 1 = GPIO38
    pi_gpio_pin_configure(BUTTON_PTT_GPIO,      PI_GPIO_PULL_DISABLE | PI_GPIO_INPUT); // (TX's DOWN/INPUT )Low = TX, High = RX, Needs to be output to TX

    initRadioUart();

    sendRadioCmdAck("AT+DMOCONNECT\r\n", 15, Connect);
    setRadioChannel(FRS_CHANNEL_1);
    sendRadioCmdAck("AT+DMOSETVOLUME=4\r\n", 19, VolSet);
    // setRadioLowPowerMode(1, 100);
    // radioStatsCallback();
    sendRadioCmdAck("AT+SETFILTER=0,0,0\r\n", 20, FilterSet);
    radioBootEvtHandler(FAL_EVT_UNBLOCK);
}

void sleepRadio()
{
    // Closing the uart device (this does free the memory... so reinit needs to happen on wakeup)
    if (pi_uart_close(&radioUart2))
	{
		LOG_PRINT("Failed to close radio uart\n");
	}
    // Pulling radio's uart rx pin low before sleeping (to prevent current leakage and/or poor reset)
    // To do this we need to switch the function of pad 062 to GPIO
    pi_pad_function_set(UART2_TX, PI_PAD_FUNC1);
    pi_gpio_flags_e uart2_TXLow = PI_GPIO_OUTPUT | PI_GPIO_DRIVE_STRENGTH_HIGH | PI_GPIO_PULL_DOWN;
    pi_gpio_pin_configure(UART2_TX, uart2_TXLow);

    radioPowerOff();
}

void wakeUpRadio()
{
    #if defined(IS_4_3_BOARD)
        pi_pad_function_set(RADIO_SLEEP, PI_PAD_FUNC1); // Alt func 1 = GPIO88
        pi_gpio_flags_e pdHigh = PI_GPIO_OUTPUT | PI_GPIO_DRIVE_STRENGTH_HIGH | PI_GPIO_PULL_UP;
        pi_gpio_pin_configure(RADIO_SLEEP, pdHigh);
        pi_gpio_pin_write(RADIO_SLEEP, 1);
    #elif defined(IS_4_5_BOARD)
        setFxl6408PinState(RADIO_PD_expandGpio, FXL6408_GPIO_OUTPUT_STATE_HIGH); // Pull Radio PD high to wake up radio (down to sleep)
    #endif

    // Switching back pad 062 to a uart port (question here is if we need to close and open back up the uart driver?? - Michael)
    initRadioUart();
}
#endif

uint16_t getCurRadioRssiValue()
{
    return currentRssiValue;
}

uint16_t getCurRadioChannel()
{
    return curRadioChannel;
}

void setCurRadioChannel(uint16_t newVal)
{
    curRadioChannel = newVal;
}

void radioBootEvtHandler(FalEvtAction action)
{
    switch (action)
    {
        case FAL_EVT_BLOCK:
            pi_evt_wait(&radioBoot_evt);
            break;
        case FAL_EVT_UNBLOCK:
            pi_evt_push(&radioBoot_evt);
            break;
        case FAL_EVT_ARM:
            pi_evt_sig_init(&radioBoot_evt);
            break;
    }
}

void radioChannelSelectEvtHandler(FalEvtAction action)
{
    switch (action)
    {
        case FAL_EVT_BLOCK:
            pi_evt_wait(&radioRssiSamplingChannelSelectEnable);
            break;
        case FAL_EVT_UNBLOCK:
            pi_evt_push(&radioRssiSamplingChannelSelectEnable);
            break;
        case FAL_EVT_ARM:
            pi_evt_sig_init(&radioRssiSamplingChannelSelectEnable);
            break;
    }
}
