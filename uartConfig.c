#include "uartConfig.h"
#include "adc.h"
#include "button.h"
#include "configurations.h"
#include "graphs.h"
#include "fg.h"

#define H2H_UART_START_BYTE         (76)
#define H2H_UART_END_BYTE           (99)
#define H2H_START_BYTE_IDX              (0)
#define H2H_CMD_IDX                     (1)
#define H2H_SUB_CMD_IDX                 (2)
#define H2H_END_BYTE_IDX                (3)

#ifdef IS_LEFT_CUP
#else // Right Cup
    #define USBC_UART_RX_START_BYTE         ('#')
    #define USBC_UART_RX_END_BYTE           ('\n')
    #define BT_ADDRESS_END_BYTE_IDX         (14)
#endif

struct pi_device uart0;
pi_evt_t waitRxUart0, waitTxUart0, mainEvt;

uint8_t rxBuffer[UART_BUFFER_SIZE] = {0};
uint8_t uartRxParseBufferUart0[UART_RX_PARSE_BUFFER_SIZE] = {0};
uint8_t uartBufferIdxUart0 = 0;
uint8_t uartEnableTx = 1;
uint8_t uartEnableRx = 1;
uint8_t uartUseCtrlFlow = 0;
uint8_t uartUseFastClk_ = 1;
#ifdef IS_LEFT_CUP
    pi_evt_t rxRightChannelResp;
    atomic_int rightUartToneFlag = ToneTriggerNeutral;
    atomic_int battPercent = PreBootVal_uart;
#else // Right Cup
    atomic_int rightUartToneFlag = ToneTriggerNeutral;
    struct pi_device uartUsbc;
    pi_evt_t waitRxUsbc, waitTxUsbc;
    extern pi_evt_t uartRxFlasherCmdEvt;
    uint8_t rxBufferUsbc[UART_BUFFER_SIZE] = {0};
    uint8_t uartRxParseBufferUsbc[UART_RX_PARSE_BUFFER_SIZE] = {0};
    uint8_t uartBufferIdxUsbc = 0;
    char btAddressString[17] = {0};
#endif

#ifdef IS_LEFT_CUP
void setBattPercent(BatteryVoltagePercent_uart percent)
{
    atomic_store(&battPercent, percent);
}

BatteryVoltagePercent_uart getBattPercent()
{
    return atomic_load(&battPercent);
}

void uart0RxCallback_Left(void *arg)
{
    if (rxBuffer[0] == H2H_UART_START_BYTE && uartBufferIdxUart0 == 0)
    {
        if (uartBufferIdxUart0 < MAX_UART_BUFFER_IDX) {
            uartRxParseBufferUart0[uartBufferIdxUart0] = rxBuffer[0];
            uartBufferIdxUart0++;
        }
        pi_uart_read_async(&uart0, rxBuffer, UART_BUFFER_SIZE, &waitRxUart0);
    }
    else
    {
        if (uartBufferIdxUart0 > 0)
        {
            if (rxBuffer[0] == H2H_UART_END_BYTE && uartBufferIdxUart0 == 3)
            {
                if (uartRxParseBufferUart0[H2H_CMD_IDX] == RightBootUp)
                {
                    sendUartH2H(Ack, getCurGraphNum());
                }
                if (uartRxParseBufferUart0[H2H_CMD_IDX] == SendBootBatteryPercent)
                {
                    setBattPercent(uartRxParseBufferUart0[2]);
                }
                else if (uartRxParseBufferUart0[H2H_CMD_IDX] == PcTestCase)
                {
                    setPCTestCaseStatus(uartRxParseBufferUart0[2]);
                    pi_evt_push(&mainEvt);
                }
                else if (uartRxParseBufferUart0[H2H_CMD_IDX] == SendBatteryVoltage)
                {
                    setBattPercent(uartRxParseBufferUart0[2]);
                    pi_evt_push(&mainEvt);
                    // printf("p: %d\n", uartRxParseBufferUart0[2]);
                }
                else if (uartRxParseBufferUart0[H2H_CMD_IDX] == SAI2Config)
                {
                    if (uartRxParseBufferUart0[H2H_SUB_CMD_IDX] == SAI2Off)
                    {
                        sendUartH2H(Ack, 1);
                    }
                    else if (uartRxParseBufferUart0[H2H_SUB_CMD_IDX] == SAI2On)
                    {
                        sendUartH2H(Ack, 1);
                    }
                }
                else if (uartRxParseBufferUart0[H2H_CMD_IDX] == WakeAdcCmd)
                {
                    // currentLeftAdcState = ADC_WAKE;
                    // pi_evt_push(&pttLeftCupNotification);
                    // wakeADC();
                    // printf("Wake up you dumb ADC, time to transmitt on the boom mic!\n");
                    // pi_time_wait_us(70000000);
                    // sendUartH2H(&uart0, &wait_tx, Ack, 1);
                }
                else if (uartRxParseBufferUart0[H2H_CMD_IDX] == SleepAdcCmd)
                {
                    // currentLeftAdcState = ADC_SLEEP;
                    // pi_evt_push(&pttLeftCupNotification);
                    // sleepADC();
                    // printf("You can go back to sleep now...\n");
                    // pi_time_wait_us(70000000);
                    // sendUartH2H(&uart0, &wait_tx, Ack, 1);
                }
                else if (uartRxParseBufferUart0[H2H_CMD_IDX] == RadioChannel)
                {
                    rightRadioChannelResp = uartRxParseBufferUart0[2];
                    pi_evt_push(&rxRightChannelResp);
                }
                else if (uartRxParseBufferUart0[H2H_CMD_IDX] == PowerStatus)
                {
                    if (uartRxParseBufferUart0[H2H_SUB_CMD_IDX] == PowerOff)
                    {
                        pi_evt_push(&rxRightPowerOffAck);
                    }
                }
                else if (uartRxParseBufferUart0[H2H_CMD_IDX] == RightToneTrigger)
                {
                    if (uartRxParseBufferUart0[H2H_SUB_CMD_IDX] == PttReleased)
                    {
                        atomic_store(&rightUartToneFlag, PttReleased);
                        if (subMode == AllOnWithWW)
                        {
                            //currentLeftAdcState = ADC_SLEEP;
                        }
                        else
                        {
                            // currentLeftAdcState = ADC_SLEEP;
                        }
                        pi_evt_push(&pttLeftCupNotification);
                        pi_evt_push(&mainEvt);
                    }
                    else if (uartRxParseBufferUart0[H2H_SUB_CMD_IDX] == PttFirstPressed)
                    {
                        atomic_store(&rightUartToneFlag, PttFirstPressed);
                        pi_evt_push(&pttLeftCupNotification);
                        pi_evt_push(&mainEvt);
                        // currentLeftAdcState = ADC_WAKE;
                    }
                }
                uartBufferIdxUart0 = 0;
            }
            else if (uartBufferIdxUart0 == 3)
            {
                uartBufferIdxUart0 = 0;
                // reset bc this is an invalid uart message
            }
            else 
            {
                if (uartBufferIdxUart0 < MAX_UART_BUFFER_IDX) {
                    uartRxParseBufferUart0[uartBufferIdxUart0] = rxBuffer[0];
                    uartBufferIdxUart0++;
                }
                else
                {
                    uartBufferIdxUart0 = 0;
                }
            }
        }
        pi_uart_read_async(&uart0, rxBuffer, UART_BUFFER_SIZE, &waitRxUart0);       
    }    
}

#else
int uart0RxCallback_Right_interrupt = 0;
extern uint8_t g_flasher_cmd_header[9];

void uart0RxCallback_Right(void *arg)
{
    if (rxBuffer[0] == H2H_UART_START_BYTE && uartBufferIdxUart0 == 0)
    {
        if (uartBufferIdxUart0 < MAX_UART_BUFFER_IDX) {
            uartRxParseBufferUart0[uartBufferIdxUart0] = rxBuffer[0];
            uartBufferIdxUart0++;
        }
        pi_uart_read_async(&uart0, rxBuffer, UART_BUFFER_SIZE, &waitRxUart0);
    }
    else
    {
        if (uartBufferIdxUart0 > 0)
        {
            if (rxBuffer[0] == H2H_UART_END_BYTE && uartBufferIdxUart0 < MAX_UART_BUFFER_IDX)
            {
                if (uartRxParseBufferUart0[1] == UartFlashMode)
                {
                    // We are going to do an update, app needs to stop
                    uart0RxCallback_Right_interrupt = 1;
                    // read the sub cmd header, switching to gap cli mode
                    pi_uart_read_async(&uart0, g_flasher_cmd_header, 9, &uartRxFlasherCmdEvt);
                }
                else if (uartRxParseBufferUart0[1] == SendBtAddress && uartBufferIdxUart0 == BT_ADDRESS_END_BYTE_IDX)
                {
                    btAddressString[0] = '$';
                    btAddressString[1] = 'B';
                    btAddressString[2] = 'A';
                    btAddressString[3] = uartRxParseBufferUart0[2];
                    btAddressString[4] = uartRxParseBufferUart0[3];
                    btAddressString[5] = uartRxParseBufferUart0[4];
                    btAddressString[6] = uartRxParseBufferUart0[5];
                    btAddressString[7] = uartRxParseBufferUart0[6];
                    btAddressString[8] = uartRxParseBufferUart0[7];
                    btAddressString[9] = uartRxParseBufferUart0[8];
                    btAddressString[10] = uartRxParseBufferUart0[9];
                    btAddressString[11] = uartRxParseBufferUart0[10];
                    btAddressString[12] = uartRxParseBufferUart0[11];
                    btAddressString[13] = uartRxParseBufferUart0[12];
                    btAddressString[14] = uartRxParseBufferUart0[13];
                    btAddressString[15] = '\n';
                    btAddressString[16] = '\0';

                    pi_uart_write_async(&uartUsbc, btAddressString, 16, &waitTxUsbc);
                    uartBufferIdxUart0 = 0;
                }
                else
                {
                    pi_evt_push(&mainEvt);
                    uartBufferIdxUart0 = 0;
                }
            }
            else 
            {
                if (uartBufferIdxUart0 < MAX_UART_BUFFER_IDX) {
                    uartRxParseBufferUart0[uartBufferIdxUart0] = rxBuffer[0];
                    uartBufferIdxUart0++;
                }
                else
                {
                    uartBufferIdxUart0 = 0;
                }
            }
        }   

        if(!uart0RxCallback_Right_interrupt)
        {
            pi_uart_read_async(&uart0, rxBuffer, UART_BUFFER_SIZE, &waitRxUart0);
        }
    }    
}

void handleDriverTestCommands(uint8_t subCmdChar)
{
    if (subCmdChar == 'A') // "#DA\n"
    {
        pi_uart_write_async(&uartUsbc, "$DA\n", 4, &waitTxUsbc);
        sendUartH2H(PcTestCase, Passive_FGTest);
        setPCTestCaseStatus(DriverFFF_FGTest);
        pi_evt_push(&mainEvt);
    }
    else if (subCmdChar == 'B') // "#DB\n"
    {
        pi_uart_write_async(&uartUsbc, "$DB\n", 4, &waitTxUsbc);
        sendUartH2H(PcTestCase, Passive_FGTest);
        setPCTestCaseStatus(DriverBFF_FGTest);
        pi_evt_push(&mainEvt);
    }
    else if (subCmdChar == 'C') // "#DC\n"
    {
        pi_uart_write_async(&uartUsbc, "$DC\n", 4, &waitTxUsbc);
        sendUartH2H(PcTestCase, Passive_FGTest);
        setPCTestCaseStatus(DriverFB_FGTest);
        pi_evt_push(&mainEvt);
    }
    else if (subCmdChar == 'D') // "#DD\n"
    {
        pi_uart_write_async(&uartUsbc, "$DD\n", 4, &waitTxUsbc);
        sendUartH2H(PcTestCase, DriverFFF_FGTest);
        setPCTestCaseStatus(BoomMic_FGTest);
        pi_evt_push(&mainEvt);
    }
    else if (subCmdChar == 'E') // "#DE\n"
    {
        pi_uart_write_async(&uartUsbc, "$DE\n", 4, &waitTxUsbc);
        sendUartH2H(PcTestCase, DriverBFF_FGTest);
        setPCTestCaseStatus(BoomMic_FGTest);
        pi_evt_push(&mainEvt);
    }
    else if (subCmdChar == 'F') // "#DF\n"
    {
        pi_uart_write_async(&uartUsbc, "$DF\n", 4, &waitTxUsbc);
        sendUartH2H(PcTestCase, DriverFB_FGTest);
        setPCTestCaseStatus(BoomMic_FGTest);
        pi_evt_push(&mainEvt);
    }
    else if (subCmdChar == 'P') // "#DP\n"
    {
        pi_uart_write_async(&uartUsbc, "$DP\n", 4, &waitTxUsbc);
        sendUartH2H(PcTestCase, DriverPinna_FGTest);
        setPCTestCaseStatus(DriverPinna_FGTest);
        pi_evt_push(&mainEvt);
    }
    else 
    {
        pi_uart_write_async(&uartUsbc, "Unhandled Cmd\n", 14, &waitTxUsbc);
    }
}

void handleExternalTestCommands(uint8_t subCmdChar)
{
    if (subCmdChar == 'A') // "#EA\n"
    {
        pi_uart_write_async(&uartUsbc, "$EA\n", 4, &waitTxUsbc);
        sendUartH2H(PcTestCase, Passive_FGTest);
        setPCTestCaseStatus(ExternalSpeakerFFF_FGTest);
        pi_evt_push(&mainEvt);
    }
    else if (subCmdChar == 'B') // "#EB\n"
    {
        pi_uart_write_async(&uartUsbc, "$EB\n", 4, &waitTxUsbc);
        sendUartH2H(PcTestCase, Passive_FGTest);
        setPCTestCaseStatus(ExternalSpeakerBFF_FGTest);
        pi_evt_push(&mainEvt);
    }
    else if (subCmdChar == 'D') // "#ED\n"
    {
        pi_uart_write_async(&uartUsbc, "$ED\n", 4, &waitTxUsbc);
        sendUartH2H(PcTestCase, ExternalSpeakerFFF_FGTest);
        setPCTestCaseStatus(BoomMic_FGTest);
        pi_evt_push(&mainEvt);
    }
    else if (subCmdChar == 'E') // "#EE\n"
    {
        pi_uart_write_async(&uartUsbc, "$EE\n", 4, &waitTxUsbc);
        sendUartH2H(PcTestCase, ExternalSpeakerBFF_FGTest);
        setPCTestCaseStatus(BoomMic_FGTest);
        pi_evt_push(&mainEvt);
    }
    else 
    {
        pi_uart_write_async(&uartUsbc, "Unhandled Cmd\n", 14, &waitTxUsbc);
    }
}

void handleGraphCommands(uint8_t subCmdChar)
{
    if (subCmdChar == 'N') // "#GN\n"
    {
        pi_uart_write_async(&uartUsbc, "$GN\n", 4, &waitTxUsbc);
        sendUartH2H(PcTestCase, Passive_FGTest);
        setPCTestCaseStatus(Passive_FGTest);
        pi_evt_push(&mainEvt);
    }
    else if (subCmdChar == 'T') // "#GT\n"
    {
        pi_uart_write_async(&uartUsbc, "$GT\n", 4, &waitTxUsbc);
        sendUartH2H(PcTestCase, Transparency_FGTest);
        setPCTestCaseStatus(Transparency_FGTest);
        pi_evt_push(&mainEvt);
    }
    else if (subCmdChar == 'A') // "#GA\n"
    {
        pi_uart_write_async(&uartUsbc, "$GA\n", 4, &waitTxUsbc);
        sendUartH2H(PcTestCase, ANC_FGTest);
        setPCTestCaseStatus(ANC_FGTest);
        pi_evt_push(&mainEvt);
    }
    else 
    {
        pi_uart_write_async(&uartUsbc, "Unhandled Cmd\n", 14, &waitTxUsbc);
    }
}

void handleBCommands(uint8_t subCmdChar)
{
    if (subCmdChar == 'M') // "#BM\n"
    {
        pi_uart_write_async(&uartUsbc, "$BM\n", 4, &waitTxUsbc);
        sendUartH2H(PcTestCase, ANC_FGTest);
        setPCTestCaseStatus(BoomMic_FGTest);
        pi_evt_push(&mainEvt);
    }
    else if (subCmdChar == 'A') // "#BA\n" (get bt address)
    {
        sendUartH2H(PcTestCase, GetBTAddress); // only send to left
    }
    else if (subCmdChar == 'P') // "#BP\n" (Power off board)
    {
        sendUartH2H(PcTestCase, PowerOffTest); // only send to left
        pi_uart_write_async(&uartUsbc, "$BP\n", 4, &waitTxUsbc);
    }
    else 
    {
        pi_uart_write_async(&uartUsbc, "Unhandled Cmd\n", 14, &waitTxUsbc);
    }
}

void handleTestCommands(uint8_t subCmdChar)
{
    if (subCmdChar == 'S') // "#TS\n"
    {
        // this should never hit
        pi_uart_write_async(&uartUsbc, "$TW\n", 4, &waitTxUsbc);
        sendUartH2H(PcTestCase, StartTest_FGTest);
        setPCTestCaseStatus(StartTest_FGTest);
        pi_evt_push(&mainEvt);
    }
    else if (subCmdChar == 'E') // "#TE\n"
    {
        pi_uart_write_async(&uartUsbc, "$TE\n", 4, &waitTxUsbc);
        sendUartH2H(PcTestCase, EndTest_FGTest);
        setPCTestCaseStatus(EndTest_FGTest);
        pi_evt_push(&mainEvt);
        FGTestEnd();
    }
    else 
    {
        pi_uart_write_async(&uartUsbc, "Unhandled Cmd\n", 14, &waitTxUsbc);
    }
}

void handleSystemCommands(uint8_t subCmdChar)
{
    if (subCmdChar == 'W') // "#FW\n" (get fw version)
    {
        setPCTestCaseStatus(GetFW);
        pi_evt_push(&mainEvt);
    }
    else if (subCmdChar == 'L') // "#VL\n" (get battery voltage level)
    {
        setPCTestCaseStatus(GetVoltage);
        pi_evt_push(&mainEvt);
    }
    else 
    {
        pi_uart_write_async(&uartUsbc, "Unhandled Cmd\n", 14, &waitTxUsbc);
    }
}

void usbcRxCallback(void *arg)
{
    if (rxBufferUsbc[0] == USBC_UART_RX_START_BYTE && uartBufferIdxUsbc == 0)
    {
        if (uartBufferIdxUsbc < MAX_UART_BUFFER_IDX) {
            uartRxParseBufferUsbc[uartBufferIdxUsbc] = rxBufferUsbc[0];
            uartBufferIdxUsbc++;
        }
    }
    else 
    {
        if (uartBufferIdxUsbc > 0)
        {
            if (rxBufferUsbc[0] == USBC_UART_RX_END_BYTE)
            {
                uint8_t cmdChar = uartRxParseBufferUsbc[1];
                uint8_t subCmdChar = uartRxParseBufferUsbc[2];

                // todo also add check on the size of the idx?
                if (!isFGTestActive() && cmdChar == 'T' && subCmdChar == 'S') // if there is not an fg test in progress and we get the test start command
                {
                    FGTestStart();

                    pi_uart_write_async(&uartUsbc, "$TS\n", 4, &waitTxUsbc);

                    // Tell the left cup the test is starting.
                    sendUartH2H(PcTestCase, StartTest_FGTest);
                    setPCTestCaseStatus(StartTest_FGTest);
                    pi_evt_push(&mainEvt);
                }
                else if (!isFGTestActive())
                {
                    // ignore command until test has started.
                }
                else // Only send the commands if the test has been started
                {
                    if (cmdChar == 'D')
                    {
                        handleDriverTestCommands(subCmdChar);
                    }
                    else if (cmdChar == 'E')
                    {
                        handleExternalTestCommands(subCmdChar);
                    }
                    else if (cmdChar == 'G')
                    {
                        handleGraphCommands(subCmdChar);
                    }
                    else if (cmdChar == 'B')
                    {
                        handleBCommands(subCmdChar);
                    }
                    else if (cmdChar == 'T')
                    {
                        handleTestCommands(subCmdChar);
                    }
                    else if (cmdChar == 'F')
                    {
                        handleSystemCommands(subCmdChar);
                    }
                    else if (cmdChar == 'V')
                    {
                        handleSystemCommands(subCmdChar);
                    }
                }  
                uartBufferIdxUsbc = 0;
            }
            else 
            {
                if (uartBufferIdxUsbc < MAX_UART_BUFFER_IDX) {
                    uartRxParseBufferUsbc[uartBufferIdxUsbc] = rxBufferUsbc[0];
                    uartBufferIdxUsbc++;
                }
                else
                {
                    uartBufferIdxUsbc = 0;
                }
            }
        }   
    }  
    pi_uart_read_async(&uartUsbc, rxBufferUsbc, UART_BUFFER_SIZE, &waitRxUsbc);

}

int32_t usbcLogPrint(void *buffer)
{
    // todo: need some event sync here as this func can be called from anywhere...
    if (buffer == NULL) {
        return -1;
    }

    const char * inputString = (char *) buffer;
    size_t bufferLength = strlen(inputString);

    // Ensure we don't exceed reasonable limits for UART transmission
    if (bufferLength >= 256) {
        return -2; // String too long or not null-terminated
    }

    return pi_uart_write(&uartUsbc, inputString, bufferLength);
}

#endif

void uartTxCallback(void *arg)
{
	return;
}

void sendUartH2H(uint8_t cmd, uint8_t subCmd)
{ // will need to updated this  && uartBufferIdxUart0 == 3) when you add another arg to this cmd
    uint8_t uartTxBuffer[4];
    uartTxBuffer[H2H_START_BYTE_IDX] = H2H_UART_START_BYTE;
    uartTxBuffer[H2H_CMD_IDX] = cmd;
    uartTxBuffer[H2H_SUB_CMD_IDX] = subCmd;
    uartTxBuffer[H2H_END_BYTE_IDX] = H2H_UART_END_BYTE;
    pi_uart_write_async(&uart0, uartTxBuffer, 4, &waitTxUart0);
}

int sendUart0(void *buffer, uint32_t size)
{
    return pi_uart_write(&uart0, buffer, size);
}

int sendUart0_async(void *buffer, uint32_t size)
{
    return pi_uart_write_async(&uart0, buffer, size, &waitTxUart0);
}

struct pi_device* getUart0()
{
    return &uart0;
}

void uartConfigure(uint8_t uartNum)
{
    configureUartPins(uartNum);

    #ifdef IS_LEFT_CUP
    pi_evt_sig_init(&mainEvt);
    #endif
    
    struct pi_uart_conf conf;
    pi_uart_conf_init(&conf);

    if (uartNum == H2H_UART_LINE)
    {
        conf.enable_tx = uartEnableTx;
        conf.enable_rx = uartEnableRx;
        conf.uart_id = H2H_UART_LINE;
        conf.word_size = PI_UART_WORD_SIZE_8_BITS;
        conf.baudrate_bps = UART0_BAUDRATE;
        // todo why no usecontrlflow here?
        conf.use_fast_clk = uartUseFastClk_;

        pi_open_from_conf(&uart0, &conf);
        if (pi_uart_open(&uart0))	{		LOG_PRINT("An error occured opening the UART device\n\n");	}

        #ifdef IS_LEFT_CUP 
            pi_evt_callback_irq_init(&waitTxUart0, uartTxCallback, NULL);

            pi_evt_callback_irq_init(&waitRxUart0, uart0RxCallback_Left, NULL);
            pi_uart_read_async(&uart0, rxBuffer, UART_BUFFER_SIZE, &waitRxUart0);
        #else // this is is only run if you are wanting to watch for rx which currently only the right cup does
            pi_evt_callback_irq_init(&waitTxUart0, uartTxCallback, NULL);

            pi_evt_callback_irq_init(&waitRxUart0, uart0RxCallback_Right, NULL);
            pi_uart_read_async(&uart0, rxBuffer, UART_BUFFER_SIZE, &waitRxUart0);
        #endif
    }
    else if (uartNum == USBC_UART_LINE)
    {
        #if defined(IS_4_5_BOARD) && !defined(IS_LEFT_CUP) // right 4.5 only
            conf.enable_tx = uartEnableTx;
            conf.enable_rx = uartEnableRx;
            conf.use_ctrl_flow = uartUseCtrlFlow;
            conf.uart_id = USBC_UART_LINE;
            conf.word_size = PI_UART_WORD_SIZE_8_BITS;
            conf.baudrate_bps = UART3_BAUDRATE;
            conf.use_fast_clk = uartUseFastClk_;

            pi_open_from_conf(&uartUsbc, &conf);
            if (pi_uart_open(&uartUsbc))	{		LOG_PRINT("An error occured opening the UART device\n\n");	}

            pi_evt_callback_irq_init(&waitTxUsbc, uartTxCallback, NULL);

            pi_evt_callback_irq_init(&waitRxUsbc, usbcRxCallback, NULL);
            pi_uart_read_async(&uartUsbc, rxBufferUsbc, UART_BUFFER_SIZE, &waitRxUsbc);

            
        #endif
    }
    else if (uartNum == JTAG_UART_LINE)
    {
        conf.enable_tx = uartEnableTx;
        conf.enable_rx = uartEnableRx;
        conf.use_ctrl_flow = uartUseCtrlFlow;
        conf.uart_id = JTAG_UART_LINE;
        conf.word_size = PI_UART_WORD_SIZE_8_BITS;
        conf.baudrate_bps = UART4_BAUDRATE;
        conf.use_fast_clk = uartUseFastClk_;

        #if defined(IS_4_3_BOARD)
            pi_open_from_conf(&uartUsbc, &conf);
            if (pi_uart_open(&uartUsbc))	{		LOG_PRINT("An error occured opening the UART device\n\n");	}
            
            #ifndef IS_LEFT_CUP // Right board
                pi_evt_callback_irq_init(&waitTxUsbc, uartTxCallback, NULL);

                pi_evt_callback_irq_init(&waitRxUsbc, usbcRxCallback, NULL);
                pi_uart_read_async(&uartUsbc, rxBufferUsbc, UART_BUFFER_SIZE, &waitRxUsbc);
            #endif

        #elif defined(IS_4_5_BOARD)
            // not yet handled, but if we want to output out of the jtag line this can still be done!
        #endif

        
    }
}

void configureUartPins(uint8_t uartNum)
{
    switch (uartNum)
    {
        case H2H_UART_LINE:
            // Setting the uart interface UART0
            pi_pad_function_set(DEFAULT_UART0_TX, PI_PAD_FUNC0);
            pi_pad_function_set(DEFAULT_UART0_RX, PI_PAD_FUNC0);

            // so tx is actually already 61, so when it is the right cup maybe we dont do this? idk if it is bad to remap to the sam var it already is?
            pi_pad_mux_group_set(H2H_UART_TX, PI_PAD_MUX_GROUP_UART0_TX);
            pi_pad_function_set(H2H_UART_TX, PI_PAD_FUNC0);

            // still need to flip the rx in either case!
            pi_pad_mux_group_set(H2H_UART_RX, PI_PAD_MUX_GROUP_UART0_RX);
            pi_pad_function_set(H2H_UART_RX, PI_PAD_FUNC0);
            break;
        case USBC_UART_LINE:
            #if defined(IS_LEFT_CUP)
            #elif defined(IS_4_5_BOARD)
                pi_pad_mux_group_set(UART3_TX_UsbC, PI_PAD_MUX_GROUP_UART3_TX);
                pi_pad_mux_group_set(UART3_RX_UsbC, PI_PAD_MUX_GROUP_UART3_RX);
                pi_pad_function_set(UART3_TX_UsbC, PI_PAD_FUNC0);
                pi_pad_function_set(UART3_RX_UsbC, PI_PAD_FUNC0);  
            #endif
            break;
        case JTAG_UART_LINE:
            #ifndef IS_LEFT_CUP 
                pi_pad_function_set(JTAG_UART4_RX, PI_PAD_082_UART4_RX_FUNC2);
                pi_pad_function_set(JTAG_UART4_TX, PI_PAD_083_UART4_TX_FUNC2);
            #endif
            break;
        default:
            LOG_PRINT("ERROR- unhandled uart interface!\n");
            break;
    }    
}