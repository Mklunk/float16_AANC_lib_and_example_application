#include "fg.h"
#include "configurations.h"
#include "graphs.h"
#include "volume.h"
#include "uartConfig.h"
#include "max17048.h"
#include "bluetooth.h"
#include "powerManagement.h"

atomic_int pcTestCaseStatus = RegularOperation_noFGTest;
uint8_t FGTestInProgress = 0;

uint16_t deviceFwVersion = 13; // note, for every sequential fw build that gets added to development, add two to this value.
uint16_t getDeviceFwVersion()
{
    #ifdef IS_LEFT_CUP
    return deviceFwVersion;
    #else
    return deviceFwVersion + 1;
    #endif
}

void microphoneTestMicrophoneSwitch(PcTestCases micTestCase)
{
    prepSFUForGraphSwitch(getGraph(CUR_GRAPH), getGraph(TDM_GRAPH));
    setCurGraph(MIC_TEST_GRAPH);

    if (micTestCase < 3)
    {
        SFUStartNewGraphMicTest(getGraph(CUR_GRAPH), getGraph(TDM_GRAPH), micTestCase, RouteExternalAudio);
        pi_sfu_volume_set(EXT_RADIO_VOL_ID, getAudioTaperValue(10), -20);
    }
    else if (micTestCase == 5)
    {
        //pinna
        SFUStartNewGraphMicTest(getGraph(CUR_GRAPH), getGraph(TDM_GRAPH), micTestCase, Pinna);
        pi_sfu_volume_set(EXT_RADIO_VOL_ID, getAudioTaperValue(10), -20);

    }
    else if (micTestCase == 6)
    {
        //boommic
        SFUStartNewGraphMicTest(getGraph(CUR_GRAPH), getGraph(TDM_GRAPH), micTestCase, RouteBoomMic);
    }
    else 
    {
        SFUStartNewGraphMicTest(getGraph(CUR_GRAPH), getGraph(TDM_GRAPH), micTestCase-2, MuteExternalAudio); // mic 1 w external speaker is micTestCase=3 (subtract 2 to get the mic number)
        pi_sfu_volume_set(EXT_RADIO_VOL_ID, getAudioTaperValue(0), -20);
    }

    pi_sfu_volume_set(INT_RADIO_VOL_ID, getAudioTaperValue(0), -20);
    pi_sfu_volume_set(BLUETOOTH_VOL_ID, getAudioTaperValue(0), -20);
    pi_sfu_volume_set(TONE_VOL_ID, getAudioTaperValue(0), -20);
}

void startFGTestCase(PcTestCases testCase)
{
    if (testCase == GetFW)
    {
        char hex_chars[] = "0123456789ABCDEF";
        uint16_t fw = getDeviceFwVersion();

        char fwString[9];
        fwString[0] = '$';
        fwString[1] = 'F';
        fwString[2] = 'W';
        fwString[3] = hex_chars[(fw >> 12) & 0xF];
        fwString[4] = hex_chars[(fw >> 8) & 0xF];
        fwString[5] = hex_chars[(fw >> 4) & 0xF];
        fwString[6] = hex_chars[(fw) & 0xF];     
        fwString[7] = '\n';
        fwString[8] = '\0';

        #ifdef IS_LEFT_CUP
        #else
            usbcLogPrint(fwString);
        #endif
        return;
    }
    else if (testCase == GetVoltage)
    {
        #ifndef IS_LEFT_CUP // right board
            float battVoltage = 0;
            max17048_get_voltage(&battVoltage);

            // Convert voltage to millivolts (assuming battVoltage is in volts)
            uint16_t battVoltage_mV = (uint16_t)(battVoltage * 1000.0f);

            // Create response string: "$VL" + voltage + "\n"
            char vlString[9];
            vlString[0] = '$';
            vlString[1] = 'V';
            vlString[2] = 'L';
            vlString[3] =  '0' + (battVoltage_mV / 1000) % 10;
            vlString[4] =  '0' + (battVoltage_mV / 100) % 10;
            vlString[5] =  '0' + (battVoltage_mV / 10) % 10;
            vlString[6] =  '0' + (battVoltage_mV) % 10;
            vlString[7] = '\n';
            vlString[8] = '\0';

            usbcLogPrint(vlString);
            return;
        #endif
    }
    else if (testCase == GetBTAddress)
    {
        #ifdef IS_LEFT_CUP
            const char* btAddress = getBtAddress();

            char response[15];
            response[0] = 76;
            response[1] = SendBtAddress;
            strncpy(&response[2], btAddress, 12);
            response[14] = 99;

            sendUart0_async(response, 15);
            pi_time_wait_us(1E3);
            return;
        #endif
    }
    else if (testCase == PowerOffTest)
    {
        #ifdef IS_LEFT_CUP
            powerOffBoard();
            return;
        #endif
    }
    else
    {
        switch (testCase)
        {
        case DriverFFF_FGTest:
            microphoneTestMicrophoneSwitch(1);
            break;
        case DriverBFF_FGTest:
            microphoneTestMicrophoneSwitch(2);
            break;
        case DriverFB_FGTest:
            microphoneTestMicrophoneSwitch(0);
            break;
        case DriverPinna_FGTest:
            microphoneTestMicrophoneSwitch(5);
            break;
        case ExternalSpeakerFFF_FGTest:
            microphoneTestMicrophoneSwitch(3); // mic 1 w external speaker is 3 (subtract 2 to get the mic number)
            break;
        case ExternalSpeakerBFF_FGTest:
            microphoneTestMicrophoneSwitch(4); // mic 2 w external speaker is 4 (subtract 2 to get the mic number)
            break;
        case Passive_FGTest:
            prepSFUForGraphSwitch(getGraph(CUR_GRAPH), getGraph(TDM_GRAPH)); // this unloads the graph
            break;
        case ANC_FGTest:
            prepSFUForGraphSwitch(getGraph(CUR_GRAPH), getGraph(TDM_GRAPH));
            setCurGraph(ANC_GRAPH);  
            SFUStartNewGraph(getGraph(CUR_GRAPH), getGraph(TDM_GRAPH));
            pi_sfu_volume_set(EXT_RADIO_VOL_ID, getAudioTaperValue(0), -20);
            pi_sfu_volume_set(INT_RADIO_VOL_ID, getAudioTaperValue(0), -20);
            pi_sfu_volume_set(BLUETOOTH_VOL_ID, getAudioTaperValue(0), -20);
            pi_sfu_volume_set(TONE_VOL_ID, getAudioTaperValue(0), -20);
            break;
        case Transparency_FGTest:
            prepSFUForGraphSwitch(getGraph(CUR_GRAPH), getGraph(TDM_GRAPH));
            setCurGraph(TRANSPARENCY_GRAPH);  
            SFUStartNewGraph(getGraph(CUR_GRAPH), getGraph(TDM_GRAPH));
            pi_sfu_volume_set(EXT_RADIO_VOL_ID, getAudioTaperValue(0), -20);
            pi_sfu_volume_set(INT_RADIO_VOL_ID, getAudioTaperValue(0), -20);
            pi_sfu_volume_set(BLUETOOTH_VOL_ID, getAudioTaperValue(0), -20);
            pi_sfu_volume_set(TONE_VOL_ID, getAudioTaperValue(0), -20);
            break;
        case BoomMic_FGTest:
            microphoneTestMicrophoneSwitch(6);
            break;
        case StartTest_FGTest:
            // setRadioChannelQueryStatus(0); // pause the channel query and printing while the test is going on
            break;
        case EndTest_FGTest:
            // setRadioChannelQueryStatus(1); // start up the channel query again now that test is done

            prepSFUForGraphSwitch(getGraph(CUR_GRAPH), getGraph(TDM_GRAPH));
            setCurGraph(ANC_GRAPH);  
            SFUStartNewGraph(getGraph(CUR_GRAPH), getGraph(TDM_GRAPH));
            break;
        default:
            break;
        }
    }
}

void setPCTestCaseStatus(PcTestCases testCase)
{
    atomic_store(&pcTestCaseStatus, testCase);
}

PcTestCases getPCTestCaseStatus()
{
    return atomic_load(&pcTestCaseStatus);
}

void FGTestStart()
{
    FGTestInProgress = 1;
}

void FGTestEnd()
{
    FGTestInProgress = 0;
}

uint8_t isFGTestActive()
{
    return FGTestInProgress;
}