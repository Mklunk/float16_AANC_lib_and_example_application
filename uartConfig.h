#ifndef __UART_CONFIG_H__
#define __UART_CONFIG_H__

#include "pmsis.h"
#include <stdatomic.h>

#define UART_BUFFER_SIZE            (1)
#define UART_RX_PARSE_BUFFER_SIZE   (25)
#define MAX_UART_BUFFER_IDX         (UART_RX_PARSE_BUFFER_SIZE - 1)

extern uint8_t uartRxParseBufferUart0[UART_RX_PARSE_BUFFER_SIZE];

extern pi_evt_t mainEvt;
extern pi_evt_t rxRightChannelResp;
extern pi_evt_t rxRightPowerOffAck;

uint8_t rightRadioChannelResp;

// defines for the uart flasher and other update commands:
#define PI_CLI_CMD_FLASHER_MRAM (1)
#define PI_CLI_CMD_FLASHER_OSPI_FLASH (2)

#define PI_CLI_SET_AND_READY (0xFE)
#define PI_CLI_SUCCESS (0xFB)

typedef enum {
    // Make numbers predictable
    Ack = 0x0,
    // InvalidMsgFormat,
    PowerStatus,
    GraphSwitch,
    HeadsetVolume,
    Bluetooth_uart,
    RadioChannel,
    MuteOn, 
    MuteOff,
    RightBootUp,
    SAI2Config,
    TdmVolumeConfig,
    RightToneTrigger,
    PcTestCase,
    UnhandledButtonPress,
    SleepAdcCmd,
    WakeAdcCmd,
    RadioBtnReset,
    SendBatteryVoltage,
    SendBootBatteryPercent,
    RequestBootBatteryPercent,
    SendBtAddress,
    NeutralNoMessage,
    // start of custom commands for update
    UartFlashMode = 0xF0
} MsgType_uart;

typedef int ChannelChangeUartCases;
enum {
    CHANNEL_SET_1 = 1,
    CHANNEL_SET_2,
    CHANNEL_SET_3,
    CHANNEL_SET_4,
    CHANNEL_SET_5,
    CHANNEL_SET_6,
    CHANNEL_SET_7,
    CHANNEL_SET_8,
    CHANNEL_SET_9,
    NO_RADIO_RESPONSE_SET,
    NO_RADIO_RESPONSE_GET,
    CHANNEL_SET_ERR,
    CHANNEL_GET_ERR,
    RADIO_RESPONSE_TIMEOUT
};

typedef uint8_t RightToneOptions_uart;
enum {
    ToneTriggerNeutral = 0,
    PttReleased,    // 1
    PttFirstPressed,     // 2
    PttPressed,     // 3
    OneTone,        // 4
    TwoTone,
    ThreeTone,
    FourTone,
    FiveTone,
    SixTone,
    SevenTone,
    EightTone,
    NineTone,
    TenTone
};

typedef enum {
    BtOn,
    RadioOn,
    ExtRadioOn, 
    AllOn,
    AllOnWithWW
} SubMode;

typedef enum {
    SAI2On,
    SAI2Off
} SAI2SubType_uart;

typedef enum {
    PowerOn,
    PowerOff
} PowerSubType_uart;

typedef enum {
    Graph1,
    Graph2
} GraphNumber_uart;

typedef enum {
    Volume0,
    Volume1,
    Volume2,
    Volume3,
    Volume4,
    Volume5,
    Volume6,
    Volume7,
    Volume8,
    Volume9,
    Volume10
} HeadsetVolume_uart;

typedef enum {
    RadioChannelUp,
    RadioChannelDown
} RadioChannelSubtype;

typedef enum {
    PreBootVal_uart,
    NoChange_uart,
    FullCharge_uart,
    Percent50_uart,
    Percent25_uart,
    PercentLowBattery_uart
} BatteryVoltagePercent_uart;

void sendUartH2H(uint8_t cmd, uint8_t subCmd);
int sendUart0(void *buffer, uint32_t size);
int sendUart0_async(void *buffer, uint32_t size);
struct pi_device* getUart0();
void setBattPercent(BatteryVoltagePercent_uart percent);
BatteryVoltagePercent_uart getBattPercent();

// typedef enum {
    
// } ;

typedef enum {
    SAI2Idle_config,
    SAI2On_config,
    SAI2Off_config
} SAI2SConfigStatus;

extern atomic_int rightUartToneFlag;

extern SubMode subMode;

void uartConfigure(uint8_t uartNum);
void configureUartPins(uint8_t uartNum);
int32_t usbcLogPrint(void *buffer);

#endif // __UART_CONFIG_H__