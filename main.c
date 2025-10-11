/*
 * Copyright (C) 2022 GreenWaves Technologies
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include <stdbool.h>
#include <stdio.h>
#include <stdatomic.h>

#include "pmsis.h"

#include "elevearAanc.h"
#include "fxl6408Config.h"
#include "configurations.h"
#include "powerManagement.h"
#include "audioPeriphriels.h"
#include "dac.h"
#include "fal_audio_architecture.h"
#include "fal_limiter.h"
#include "fal_logging.h"
#include "uartConfig.h"
#include "fg.h"
#include "volume.h"
#include "button.h"
#include "adaptivePower.h"
#include "adc.h"
#include "peripheralHandler.h"
#include "radio.h"
#include "graphs.h"

#include "bsp/bsp.h"
#include "build/AncG_L2_Descr.h"
#include "sfu_pmsis_runtime.h"
#include "dt.h"
#include "fxl6408.h"

#ifdef IS_LEFT_CUP
    #include "tone_stream/tone_stream.h"
    #include "bluetooth.h"
#endif

#define PDM_CLK_FREQ     ( 3072000 )
#define TDM_SAMPLE_RATE  ( 48000 )

#define NUM_TDM_CHANS        ( 8 )        // Prepare 8 TDM Channels, since MCHStreamer support only TDM8
#define NUM_ACTIVE_RX_CHANS  ( 1 )
#define NUM_ACTIVE_TX_CHANS  ( 1 )

#define SAI_FB           ( 0 )
#define SAI_FF_DAC       ( 1 )

#define FRAME_ADVANCE 128

__attribute__((section(".heapl2ram"))) float outerMicPingPongBuffer[2][FRAME_ADVANCE];
__attribute__((section(".heapl2ram"))) float innerMicPingPongBuffer[2][FRAME_ADVANCE];

static pi_device_t sai_dev_pdm_fb;
static pi_device_t sai_dev_pdm_ff_dac;

void initPinsForI2C()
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


typedef struct {
    pi_evt_t sfuOutEvent;
    pi_sfu_mem_port_t *port;
    pi_sfu_buffer_t buffers[2];
    volatile int bufferIdx;
    volatile int bufferCnt;
    pi_evt_t frameReadyEvent;
} SfuMemOut;

static SfuMemOut outerMicOut;
static SfuMemOut innerMicOut;

static int32_t frameCounter = 0;

// UART-related event declarations
pi_evt_t proc_task_pdmin;
pi_evt_t systemSetupComplete;
pi_evt_t main_exit_wait;
pi_evt_t mainEvt;
SubMode subMode = AllOn;

#ifdef IS_LEFT_CUP
    pi_evt_t subMenuTimeout;
    pi_evt_t radioCmdRespTimeout;
    pi_evt_t rxRightPowerOffAck;
    pi_evt_t rxRightPowerOffAckTimeout;

    HeadphoneButtonState headphoneButtonState = DEFAULT;
    uint8_t radioVolume = 3;
#else
    pi_evt_t rxLeftAck;
    pi_evt_t rxLeftAckTimeout;
    volatile int leftAckRx = 0;
#endif

void startNewSubMode(SubMode mode)
{
    switch (mode)
    {
        case BtOn:
            #ifdef IS_LEFT_CUP
                sendUartH2H(TdmVolumeConfig, BtOn);
            #else
                // sleepRadio();
            #endif

            pi_sfu_volume_set(EXT_RADIO_VOL_ID, getAudioTaperValue(0), -20);
            pi_sfu_volume_set(INT_RADIO_VOL_ID, getAudioTaperValue(0), -20);
            pi_sfu_volume_set(BLUETOOTH_VOL_ID, getAudioTaperValue(10), -20);

            #ifdef IS_LEFT_CUP
                triggerVoicePrompt(BtOn_tone);
            #endif

            break;
        case RadioOn:
            #ifdef IS_LEFT_CUP
                sendUartH2H(TdmVolumeConfig, RadioOn);
            #else
                // wakeUpRadio();
            #endif

            pi_sfu_volume_set(EXT_RADIO_VOL_ID, getAudioTaperValue(0), -20);
            pi_sfu_volume_set(INT_RADIO_VOL_ID, getAudioTaperValue(10), -20);
            pi_sfu_volume_set(BLUETOOTH_VOL_ID, getAudioTaperValue(0), -20);

            #ifdef IS_LEFT_CUP
                triggerVoicePrompt(RadioOn_tone);
            #endif
            break;
        case ExtRadioOn:
            #ifdef IS_LEFT_CUP
                sendUartH2H(TdmVolumeConfig, ExtRadioOn);
            #else
                // sleepRadio();
            #endif

            pi_sfu_volume_set(EXT_RADIO_VOL_ID, getAudioTaperValue(10), -20);
            pi_sfu_volume_set(INT_RADIO_VOL_ID, getAudioTaperValue(0), -20);
            pi_sfu_volume_set(BLUETOOTH_VOL_ID, getAudioTaperValue(0), -20);

            #ifdef IS_LEFT_CUP
                triggerVoicePrompt(ExtRadioOn_tone);
            #endif
            break;
        case AllOn:
            #ifdef IS_LEFT_CUP
                sendUartH2H(TdmVolumeConfig, AllOn);
            #else
                // wakeUpRadio();
            #endif

            pi_sfu_volume_set(EXT_RADIO_VOL_ID, getAudioTaperValue(10), -20);
            pi_sfu_volume_set(INT_RADIO_VOL_ID, getAudioTaperValue(10), -20);
            pi_sfu_volume_set(BLUETOOTH_VOL_ID, getAudioTaperValue(10), -20);

            #ifdef IS_LEFT_CUP
                triggerVoicePrompt(AllOn_tone);
            #endif
            break;
        #if defined(WAKEWORD) && !defined(IS_LEFT_CUP)
        case AllOnWithWW:
            #ifdef IS_LEFT_CUP
                sendUartH2H(TdmVolumeConfig, AllOnWithWW);
            #else
                // wakeUpRadio();
            #endif
            pi_sfu_volume_set(EXT_RADIO_VOL_ID, getAudioTaperValue(10), -20);
            pi_sfu_volume_set(INT_RADIO_VOL_ID, getAudioTaperValue(10), -20);
            pi_sfu_volume_set(BLUETOOTH_VOL_ID, getAudioTaperValue(10), -20);
            LOG_PRINT("Now all are on with ww\n");
            #ifdef IS_LEFT_CUP
                triggerVoicePrompt(AllOn_tone);
                triggerVoicePrompt(RadioOn_tone);
            #endif
            break;
        #endif
        default:
            break;
    }
}

void modeSwitch(uint8_t graphNum)
{
    #ifdef IS_LEFT_CUP
        // Acquire lock to prevent tones from playing during graph switch
        toneGraphLock_acquire();

        switchGraph();
        sendUartH2H(GraphSwitch, getCurGraphNum());
    #else
        if (isFGTestActive())
        {
            FGTestEnd();
        }

        switch (graphNum)
        {
        case 0:
            setCurGraph(ANC_GRAPH);
            break;
        case 1:
            setCurGraph(TRANSPARENCY_GRAPH);
            break;
        default:
            LOG_PRINT("ERROR, Graph number %u not handled!\n", graphNum);
            break;
        }
    #endif

    prepSFUForGraphSwitch(getGraph(PREV_GRAPH), getGraph(TDM_GRAPH));
    SFUStartNewGraph(getGraph(CUR_GRAPH), getGraph(TDM_GRAPH));

    #ifdef IS_LEFT_CUP
        // Release lock after graph switch completes
        toneGraphLock_release();

        switch (getCurGraphNum())
        {
        case 0:
            triggerVoicePrompt(AncMode_tone);
            break;
        case 1:
            triggerVoicePrompt(TransparencyMode_tone);
            break;
        default:
            LOG_PRINT("ERROR, Graph number %u not handled!\n", getCurGraphNum());
            break;
        }
    #endif

}

static pi_err_t setup_pdm_stream(uint8_t sai_port)
{
    pi_device_t *pdm_dev = NULL;
    pi_i2s_conf_t i2s_conf;

    switch (sai_port)
    {
    case SAI_FB:
        pdm_dev = &sai_dev_pdm_fb;
        break;
    case SAI_FF_DAC:
        pdm_dev = &sai_dev_pdm_ff_dac;
        break;
    default:
        return PI_FAIL;
    }

    sai_pad_init(sai_port);

    pi_i2s_conf_init(&i2s_conf);
    i2s_conf.mode               = PI_I2S_MODE_PDM;
    i2s_conf.frame_clk_freq     = PDM_CLK_FREQ;
    i2s_conf.itf                = sai_port;
    i2s_conf.options            = PI_I2S_OPT_REF_CLK_FAST;
    i2s_conf.pdm_direction      = 0b10;

    pi_open_from_conf(pdm_dev, &i2s_conf);
    if (pi_i2s_open(pdm_dev))
    {
        return PI_FAIL;
    }
    return PI_OK;
}

static pi_err_t bind_pdm_stream(uint8_t sai_port)
{
    pi_err_t err = PI_OK;

    if (sai_port == SAI_FB)
    {
        pi_sfu_pdm_itf_id_t itf_id[4] = {
            {SAI_FB, 0, 0},
            {SAI_FB, 1, 0},
            {SAI_FB, 2, 0},
            {SAI_FB, 3, 0},
        };
        if (PI_OK != pi_sfu_graph_pdm_bind(getGraph(ANC_GRAPH), SFU_Name(AncG, innerMicIn1), &itf_id[2])) // fb mic
        {
            err = PI_FAIL;
        }

        // Bind TRANSPARENCY_GRAPH feedback mic
        if (PI_OK != pi_sfu_graph_pdm_bind(getGraph(TRANSPARENCY_GRAPH), SFU_Name(protectedTransparencyG, micFeedback), &itf_id[2])) // fb mic
        {
            err = PI_FAIL;
        }
    }
    else if (sai_port == SAI_FF_DAC)
    {
        pi_sfu_pdm_itf_id_t itf_id[4] = {
            {SAI_FF_DAC, 0, 1},
            {SAI_FF_DAC, 1, 0},
            {SAI_FF_DAC, 2, 0},
            {SAI_FF_DAC, 3, 0},
        };

        if (PI_OK != pi_sfu_graph_pdm_bind(getGraph(ANC_GRAPH), SFU_Name(AncG, pdmOut1), &itf_id[0]))
        {
            err = PI_FAIL;
        }
        if (PI_OK != pi_sfu_graph_pdm_bind(getGraph(ANC_GRAPH), SFU_Name(AncG, outerRearMicIn1), &itf_id[2])) // rear
        {
            err = PI_FAIL;
        }
        if (PI_OK != pi_sfu_graph_pdm_bind(getGraph(ANC_GRAPH), SFU_Name(AncG, outerFrontMicIn1), &itf_id[3])) // front
        {
            err = PI_FAIL;
        }

        // Bind TRANSPARENCY_GRAPH
        if (PI_OK != pi_sfu_graph_pdm_bind(getGraph(TRANSPARENCY_GRAPH), SFU_Name(protectedTransparencyG, pdmOut), &itf_id[0]))
        {
            err = PI_FAIL;
        }
        if (PI_OK != pi_sfu_graph_pdm_bind(getGraph(TRANSPARENCY_GRAPH), SFU_Name(protectedTransparencyG, micRear), &itf_id[2])) // rear
        {
            err = PI_FAIL;
        }
        if (PI_OK != pi_sfu_graph_pdm_bind(getGraph(TRANSPARENCY_GRAPH), SFU_Name(protectedTransparencyG, micFront), &itf_id[3])) // front
        {
            err = PI_FAIL;
        }
    }

    return err;
}


static void sfu_mem_out_interrupt_handler(void *arg) {
    SfuMemOut *memOut = (SfuMemOut *)arg;

    // Enqueue next buffer
    pi_sfu_enqueue(getGraph(ANC_GRAPH), memOut->port, &memOut->buffers[memOut->bufferIdx]);

    // Update counters
    memOut->bufferCnt++;
    memOut->bufferIdx ^= 1;

    // printf("interrupting %d %d %d %d\n", outerMicOut[0].bufferCnt, outerMicOut[1].bufferCnt, innerMicOut[0].bufferCnt, innerMicOut[1].bufferCnt);

    pi_evt_push_from_irq(&memOut->frameReadyEvent);
}


static pi_err_t setup_mem_out_channel(SfuMemOut *memOut, int32_t id) {
    // Get port refs
    memOut->port = pi_sfu_mem_port_get(getGraph(ANC_GRAPH), id);

    if (memOut->port == NULL) {
        LOG_PRINT("Failed to get mem io references\n");
        return PI_FAIL;
    }

    // Prepare buffer transfer callback
    pi_evt_callback_irq_init(&memOut->sfuOutEvent, sfu_mem_out_interrupt_handler, memOut);

    memOut->bufferIdx = 0;
    memOut->bufferCnt = 0;

    // Allocate IO buffers
    for (int i = 0; i < 2; i++) {
        void *data = pi_l2_malloc(1 * sizeof(int32_t));
        if (data == NULL) return PI_FAIL;
        pi_sfu_buffer_init(&memOut->buffers[i], data, 1, sizeof(int32_t));
        memOut->buffers[i].task = &memOut->sfuOutEvent;
    }

    // Enqueue first two buffers
    for (int i = 0; i < 2; i++) {
        pi_sfu_enqueue(getGraph(ANC_GRAPH), memOut->port, &memOut->buffers[i]);
    }

    return PI_OK;
}


static pi_err_t setup_mem_outs(void) {
    pi_err_t err = PI_OK;

    pi_evt_sig_init(&outerMicOut.frameReadyEvent);
    pi_evt_sig_init(&innerMicOut.frameReadyEvent);

    if (PI_OK != setup_mem_out_channel(&outerMicOut, AncG_outerMicMemOut1))
    {
        err = PI_FAIL;
    }
    if (PI_OK != setup_mem_out_channel(&innerMicOut, AncG_innerMicMemOut1))
    {
        err = PI_FAIL;
    }
    return err;
}


// static int open_tdm() {
//     int err = 0;
//     int32_t rx_stream_ch[NUM_ACTIVE_RX_CHANS];
//     int32_t tx_stream_ch[NUM_ACTIVE_TX_CHANS];
//     struct pi_i2s_conf tdm_conf;
//     pi_i2s_conf_init(&tdm_conf);

//     sai_pad_init(SAI_TDM);

//     tdm_conf.itf = SAI_TDM;
//     tdm_conf.frame_clk_freq = TDM_SAMPLE_RATE;
//     tdm_conf.slot_width = TDM_WORD_SIZE;
//     tdm_conf.channels = NUM_TDM_CHANS;
//     tdm_conf.options = PI_I2S_OPT_EXT_CLK |    // Use external clk
//                        PI_I2S_OPT_EXT_WS |     // Use external WS
//                        PI_I2S_OPT_FULL_DUPLEX ;

//     pi_open_from_conf(&sai_dev_tdm, &tdm_conf);
//     if (pi_i2s_open(&sai_dev_tdm))
//         printf("Failed to open SAI %d in I2S mode\n", SAI_TDM);

//     // Rx slot
//     pi_sfu_i2s_itf_id_t rx_itf_id = {SAI_TDM, 0};
//     err += pi_sfu_graph_i2s_bind(sfu_graph, SFU_Name(AncG, tdmIn1), &rx_itf_id, &rx_stream_ch[0]);
//     // err += pi_sfu_graph_i2s_bind(sfu_graph, SFU_Name(AncG, tdmIn2), &rx_itf_id, &rx_stream_ch[1]);
//     // err += pi_sfu_graph_i2s_bind(sfu_graph, SFU_Name(AncG, tdmIn3), &rx_itf_id, &rx_stream_ch[2]);
//     // err += pi_sfu_graph_i2s_bind(sfu_graph, SFU_Name(AncG, tdmIn4), &rx_itf_id, &rx_stream_ch[3]);

//     // Tx slot
//     pi_sfu_i2s_itf_id_t tx_itf_id = {SAI_TDM, 1};
//     err += pi_sfu_graph_i2s_bind(sfu_graph, SFU_Name(AncG, tdmOut1), &tx_itf_id, &tx_stream_ch[0]);
//     // err += pi_sfu_graph_i2s_bind(sfu_graph, SFU_Name(AncG, tdmOut2), &tx_itf_id, &tx_stream_ch[1]);
//     // err += pi_sfu_graph_i2s_bind(sfu_graph, SFU_Name(AncG, tdmOut3), &tx_itf_id, &tx_stream_ch[2]);
//     // err += pi_sfu_graph_i2s_bind(sfu_graph, SFU_Name(AncG, tdmOut4), &tx_itf_id, &tx_stream_ch[3]);
//     // err += pi_sfu_graph_i2s_bind(sfu_graph, SFU_Name(AncG, tdmOut5), &tx_itf_id, &tx_stream_ch[4]);
//     // err += pi_sfu_graph_i2s_bind(sfu_graph, SFU_Name(AncG, tdmOut6), &tx_itf_id, &tx_stream_ch[5]);
//     // err += pi_sfu_graph_i2s_bind(sfu_graph, SFU_Name(AncG, tdmOut7), &tx_itf_id, &tx_stream_ch[6]);
//     // err += pi_sfu_graph_i2s_bind(sfu_graph, SFU_Name(AncG, tdmOut8), &tx_itf_id, &tx_stream_ch[7]);
//     if (err != 0)
//     {
//         printf("Unable to bind I2S(SAI: %d) to SFU STREAM block\n", SAI_TDM);
//         return -1;
//     }

//     struct pi_i2s_channel_conf i2s_slot_conf;
//     pi_i2s_channel_conf_init(&i2s_slot_conf);

//     for (uint8_t i=0; i<(uint8_t) NUM_ACTIVE_RX_CHANS; i++)
//     {
//         i2s_slot_conf.options = PI_I2S_OPT_IS_RX | PI_I2S_OPT_ENABLED;
//         i2s_slot_conf.word_size = TDM_WORD_SIZE;
//         i2s_slot_conf.format = PI_I2S_CH_FMT_DATA_ORDER_MSB | PI_I2S_CH_FMT_DATA_ALIGN_LEFT | PI_I2S_CH_FMT_DATA_SIGN_NO_EXTEND;
//         i2s_slot_conf.stream_id = rx_stream_ch[i];

//         if (pi_i2s_channel_conf_set(&sai_dev_tdm, i, &i2s_slot_conf))
//             return -1;
//     }

//     for (uint8_t i=0; i<(uint8_t) NUM_ACTIVE_TX_CHANS; i++)
//     {
//         i2s_slot_conf.options = PI_I2S_OPT_IS_TX | PI_I2S_OPT_ENABLED;
//         i2s_slot_conf.word_size = TDM_WORD_SIZE;
//         i2s_slot_conf.format = PI_I2S_CH_FMT_DATA_ORDER_MSB | PI_I2S_CH_FMT_DATA_ALIGN_LEFT | PI_I2S_CH_FMT_DATA_SIGN_NO_EXTEND;
//         i2s_slot_conf.stream_id = tx_stream_ch[i];

//         if (pi_i2s_channel_conf_set(&sai_dev_tdm, i, &i2s_slot_conf))
//             return -1;
//     }

//     return 0;
// }

#ifdef IS_LEFT_CUP
void leftUartRx()
{
    pi_evt_wait(&systemSetupComplete);

    int ct=0;
	while (1)
    {
        pi_evt_sig_init(&mainEvt);
        pi_evt_wait(&mainEvt);

        int pcTestCaseStatusCheck = getPCTestCaseStatus();
        setPCTestCaseStatus(RegularOperation_noFGTest);
        if (pcTestCaseStatusCheck != RegularOperation_noFGTest)
        {
            startFGTestCase(pcTestCaseStatusCheck);
        }

        BatteryVoltagePercent_uart battPercentCheck = getBattPercent();
        if (battPercentCheck != NoChange_uart)
        {
            switch (battPercentCheck)
            {
            case FullCharge_uart:
                triggerVoicePrompt(PercentFullCharge);
                break;
            case Percent50_uart:
                triggerVoicePrompt(Percent50);
                break;
            case Percent25_uart:
                triggerVoicePrompt(Percent25);
                break;
            case PercentLowBattery_uart:
                triggerVoicePrompt(PercentLowBattery);
                powerOffBoard();
                break;
            default:
                break;
            }
            setBattPercent(NoChange_uart);
        }

        int rightToneFlagCheck = atomic_load(&rightUartToneFlag);
        if (rightToneFlagCheck == PttReleased)
        {
            // pi_sfu_volume_set(TONE_VOL_ID, getAudioTaperValue(10), -20);
            ct=0; // todo only set if wakeword
            triggerVoicePrompt(PttStart); // I flipped the tones for ptt start and stop bc i think it sounds better this way.
            atomic_store(&rightUartToneFlag, ToneTriggerNeutral);
        }
        else if (rightToneFlagCheck == PttFirstPressed)
        {
            triggerVoicePrompt(PttEnd);
            // pi_sfu_volume_set(TONE_VOL_ID, getAudioTaperValue(3), -20);
            atomic_store(&rightUartToneFlag, PttPressed);
        }

        #ifdef WAKEWORD
        else if (rightToneFlagCheck == PttPressed)
        {
            ct++;
            if (ct%240==0)
            {
                ct=0;
                pi_sfu_volume_set(TONE_VOL_ID, getAudioTaperValue(3), -20);
                triggerVoicePrompt(PttEnd);
                pi_sfu_volume_set(TONE_VOL_ID, getAudioTaperValue(6), -20);
                triggerVoicePrompt(PttEnd);
            }
        }
        #endif
    };
}

// #define IS_LEFT_CUP
#ifdef IS_LEFT_CUP

#define SUBMENU_TIMEOUT_WAIT (5E6)
#define RADIO_RESP_TIMEOUT_WAIT (8E6)

void subMenuTimeoutCallback(void *arg)
{
    headphoneButtonState = DEFAULT;
    triggerVoicePrompt(ExitingMenu_tone);
}

void radioCmdRespTimeoutCallback(void *arg)
{
    rightRadioChannelResp = RADIO_RESPONSE_TIMEOUT;
    pi_evt_push(&rxRightChannelResp);
}

void handleRadioChannelChange(int prevChannelNum)
{
    // send channel change cmd
    sendUartH2H(RadioChannel, getCurRadioChannel());

    pi_evt_sig_init(&rxRightChannelResp);
    pi_evt_callback_no_irq_init(&radioCmdRespTimeout, radioCmdRespTimeoutCallback, NULL);
    pi_evt_push_delayed_us(&radioCmdRespTimeout, RADIO_RESP_TIMEOUT_WAIT);

    pi_evt_wait(&rxRightChannelResp);
    pi_evt_cancel_delayed_us(&radioCmdRespTimeout);

    switch (rightRadioChannelResp)
    {
        case NO_RADIO_RESPONSE_SET:
        case NO_RADIO_RESPONSE_GET:
            triggerVoicePrompt(Percent25);
            setCurRadioChannel(prevChannelNum);
            break;
        case CHANNEL_SET_ERR:
        case CHANNEL_GET_ERR:
            triggerVoicePrompt(Percent50);
            setCurRadioChannel(prevChannelNum);
            break;
        case RADIO_RESPONSE_TIMEOUT:
            triggerVoicePrompt(BtOn_tone);
            setCurRadioChannel(prevChannelNum);
            break;
        case CHANNEL_SET_1:
        case CHANNEL_SET_2:
        case CHANNEL_SET_3:
        case CHANNEL_SET_4:
        case CHANNEL_SET_5:
        case CHANNEL_SET_6:
        case CHANNEL_SET_7:
        case CHANNEL_SET_8:
        case CHANNEL_SET_9:
            if (rightRadioChannelResp != getCurRadioChannel())
            {
                triggerVoicePrompt(10 + rightRadioChannelResp);
                triggerVoicePrompt(10 + getCurRadioChannel());
                triggerVoicePrompt(PercentLowBattery);
                setCurRadioChannel(rightRadioChannelResp);
            }
            break;
        default:
            triggerVoicePrompt(PercentFullCharge);
            break;
    }
}

void curChannelVoicePrompt(int channel)
{
    if (channel == 9)
    {
        triggerVoicePrompt(RadioChannel7_tone);
        triggerVoicePrompt(Lead_tone);
    }
    else if (channel == 8)
    {
        triggerVoicePrompt(RadioChannel7_tone);
        triggerVoicePrompt(Wingwalker_tone);
    }
    else
    {
        triggerVoicePrompt(10 + channel);
    }
}

void volumeChange(BtnType type)
{
    switch (subMode)
    {
        case AllOn:
        case RadioOn:
            if (type == BtnUp)
            {
                if (radioVolume + 1 <= 8)
                {
                    radioVolume++;
                }
                else
                {
                    radioVolume = 1;
                }
            }
            else if (type == BtnDown)
            {
                if (radioVolume - 1 >= 1)
                {
                    radioVolume--;
                }
                else
                {
                    radioVolume = 8;
                }
            }
            break;
        case BtOn:
            changeVolume(type);
            break;
        case ExtRadioOn:
            break;
        default:
            break;
    }
}

void radioChannelChange(BtnType type)
{
    int prevRadioChannel = getCurRadioChannel();

    if (type == BtnUp)
    {
        uint16_t curChannel = getCurRadioChannel();
        if (curChannel + 1 <= 9)
        {
            setCurRadioChannel(curChannel + 1);
        }
        else
        {
            setCurRadioChannel(1);
        }
    }
    else if (type == BtnDown)
    {
        uint16_t curChannel = getCurRadioChannel();
        if (curChannel - 1 >= 1)
        {
            setCurRadioChannel(curChannel - 1);
        }
        else
        {
            setCurRadioChannel(9);
        }
    }

    pi_evt_cancel_delayed_us(&subMenuTimeout);
    handleRadioChannelChange(prevRadioChannel);
    curChannelVoicePrompt(getCurRadioChannel());
    pi_evt_push_delayed_us(&subMenuTimeout, SUBMENU_TIMEOUT_WAIT);
}

void leftButtonHandler()
{
    // todo add a wait to make sure everything is configured before we start handling buttons!!
    configureButtonPins();

    pi_evt_wait(&systemSetupComplete);

    while (1)
    {
        watchdogCheckin(35E6);
        pi_evt_wait(&btnPressNotif);

        watchdogCheckin(35E6);
        pi_evt_cancel_delayed_us(&pttPressTimeout); // Cancel timeout event

        ButtonStatus action = determineButtonAction();
        if (action != BUTTON_NOT_PRESSED)
        {
            // Handle the determined action here
            switch (action) {
                case BUTTON_1_FUNCTION_1: // mode
                    modeSwitch(0);
                    break;
                case BUTTON_1_FUNCTION_2: // mute
                    #ifdef IS_4_5_BOARD
                        LOG_PRINT("POWER OFF\n");
                        powerOffBoard();
                    #else
                        modeSwitch(0);
                        break;
                    #endif
                    break;
                case BUTTON_0_FUNCTION_1: // -
                    if (headphoneButtonState == DEFAULT)
                    {
                        volumeChange(BtnDown);
                    }
                    else if (headphoneButtonState == RADIO)
                    {
                        radioChannelChange(BtnDown);
                    }
                    else if (headphoneButtonState == SRC_SWITCH)
                    {
                        pi_evt_cancel_delayed_us(&subMenuTimeout); // Momentarily pause timeout event
                        switch (subMode)
                        {
                            case RadioOn:
                                #if defined(WAKEWORD) && defined(IS_LEFT_CUP)
                                subMode = AllOnWithWW;
                                setLeftAdcState(ADC_WAKE);
                                pi_evt_push(&pttLeftCupNotification);
                                break;
                                #else
                                subMode = BtOn;
                                break;
                                #endif
                            case ExtRadioOn:
                                subMode = RadioOn;
                                break;
                            case AllOn:
                                subMode = ExtRadioOn;
                                break;
                            case BtOn:
                                subMode = AllOn;
                                break;
                            #if defined(WAKEWORD) && defined(IS_LEFT_CUP)
                            case AllOnWithWW:
                                subMode = BtOn;
                                setLeftAdcState(ADC_SLEEP);
                                pi_evt_push(&pttLeftCupNotification);
                                break;
                            #endif
                            default:
                                break;
                        }
                        startNewSubMode(subMode);
                        pi_evt_push_delayed_us(&subMenuTimeout, SUBMENU_TIMEOUT_WAIT); // timeout after SUBMENU_TIMEOUT_WAIT and exit sub menu
                    }
                    break;
                case BUTTON_2_FUNCTION_1: // +
                    if (headphoneButtonState == DEFAULT)
                    {
                        volumeChange(BtnUp);
                    }
                    else if (headphoneButtonState == RADIO)
                    {
                        radioChannelChange(BtnUp);
                    }
                    else if (headphoneButtonState == SRC_SWITCH)
                    {
                        pi_evt_cancel_delayed_us(&subMenuTimeout); // Momentarily pause timeout event
                        switch (subMode)
                        {
                            case AllOn:
                                subMode = BtOn;
                                break;
                            case BtOn:
                                subMode = RadioOn;
                                break;
                            case RadioOn:
                                subMode = ExtRadioOn;
                                break;
                            case ExtRadioOn:
                                #if defined(WAKEWORD) && defined(IS_LEFT_CUP)
                                subMode = AllOnWithWW;
                                setLeftAdcState(ADC_WAKE);
                                pi_evt_push(&pttLeftCupNotification);
                                break;
                                #else
                                subMode = AllOn;
                                break;
                                #endif
                            #if defined(WAKEWORD) && defined(IS_LEFT_CUP)
                            case AllOnWithWW:
                                subMode = AllOn;
                                setLeftAdcState(ADC_SLEEP);
                                pi_evt_push(&pttLeftCupNotification); // todo: why push this?
                                break;
                            #endif
                            default:
                                break;
                        }
                        startNewSubMode(subMode);
                        pi_evt_push_delayed_us(&subMenuTimeout, SUBMENU_TIMEOUT_WAIT); // timeout after SUBMENU_TIMEOUT_WAIT and exit sub menu
                    }
                    break;
                case BUTTON_0_FUNCTION_2: // channel selection submenu
                    if (headphoneButtonState == DEFAULT)
                    {
                        headphoneButtonState = RADIO;
                        triggerVoicePrompt(RadioChannelSelection_tone);
                        curChannelVoicePrompt(getCurRadioChannel());

                        pi_evt_callback_no_irq_init(&subMenuTimeout, subMenuTimeoutCallback, NULL);
                        pi_evt_push_delayed_us(&subMenuTimeout, SUBMENU_TIMEOUT_WAIT); // timeout after SUBMENU_TIMEOUT_WAIT and exit sub menu
                    }
                    else if (headphoneButtonState == RADIO)
                    {
                        headphoneButtonState = DEFAULT;
                        triggerVoicePrompt(ExitingMenu_tone);
                        pi_evt_cancel_delayed_us(&subMenuTimeout); // Cancel timeout bc they button pressed to leave
                    }
                    else
                    {
                        //do nothing, the radio button will only work in default or radio.
                    }
                    break;
                case BUTTON_2_FUNCTION_2: // comms selection submenu
                    if (headphoneButtonState == DEFAULT)
                    {
                        headphoneButtonState = SRC_SWITCH;
                        triggerVoicePrompt(CommsSelection_tone);

                        switch (subMode)
                        {
                            case AllOn:
                                triggerVoicePrompt(AllOn_tone);
                                break;
                            case BtOn:
                                triggerVoicePrompt(BtOn_tone);
                                break;
                            case RadioOn:
                                triggerVoicePrompt(RadioOn_tone);
                                break;
                            case ExtRadioOn:
                                triggerVoicePrompt(ExtRadioOn_tone);
                                break;
                            #if defined(WAKEWORD) && defined(IS_LEFT_CUP)
                            case AllOnWithWW:
                                triggerVoicePrompt(AllOn_tone);
                                triggerVoicePrompt(RadioOn_tone);
                                break;
                            #endif
                            default:
                                break;
                        }
                        pi_evt_callback_no_irq_init(&subMenuTimeout, subMenuTimeoutCallback, NULL);
                        pi_evt_push_delayed_us(&subMenuTimeout, SUBMENU_TIMEOUT_WAIT); // timeout after SUBMENU_TIMEOUT_WAIT and exit sub menu
                    }
                    else if (headphoneButtonState == SRC_SWITCH)
                    {
                        headphoneButtonState = DEFAULT;
                        triggerVoicePrompt(ExitingMenu_tone);
                        pi_evt_cancel_delayed_us(&subMenuTimeout); // Cancel timeout bc they button pressed to leave
                    }
                    else
                    {
                        //do nothing, the srcSwitch button will only work in default or srcSwitch.
                    }
                    break;
                case BUTTON_0_2_FUNCTION:
                    btButton();
                    break;
                default:
                    LOG_PRINT("No function set yet for %u\n", action);
                    break;
            }

            // These are long hold actions - need to consume subsequent releases so that two button actions aren't triggered for one long press
            if (action == BUTTON_0_FUNCTION_2 || action == BUTTON_1_FUNCTION_2 || action == BUTTON_2_FUNCTION_2 || action == BUTTON_0_2_FUNCTION)
            {
                pauseWatchdogTimeout(); // Cancel timeout event // todo this is temporary...
                waitTillRelease();
                // todo maybe add a timeout for this
            }
        }

        configureLeftFallTrigger();
    }
}

#endif

#else
void expanderQuery()
{
    pi_evt_wait(&systemSetupComplete);

    uint32_t twoSecWaitBetweenChargerStatusChecks = 2E6;

    // Check the battery level every 2 minutes
    uint8_t batteryCheckInterval = 60; // 2sec * 60 = 2 minutes // make static?
    uint8_t loopCnt = 0;

    while (1)
    {
        handleChargingCheck();

        if (loopCnt == batteryCheckInterval)
        {
            loopCnt = 0;
            handleBatteryLevelCheck();
        }
        else
        {
            loopCnt++;
        }

        pi_time_wait_us(twoSecWaitBetweenChargerStatusChecks);
    }
}

void rightUartRx()
{
	while (1)
    {
		pi_evt_sig_init(&mainEvt);
		pi_evt_wait(&mainEvt);

        int pcTestCaseStatusCheck = getPCTestCaseStatus();
        setPCTestCaseStatus(RegularOperation_noFGTest);
        if (pcTestCaseStatusCheck != RegularOperation_noFGTest)
        {
            startFGTestCase(pcTestCaseStatusCheck);
        }
        else
        {
            uint8_t uartCmd = uartRxParseBufferUart0[1];
            uint8_t uartSubCmd = uartRxParseBufferUart0[2];

            if (uartCmd == HeadsetVolume)
            {
                setCurrentVolume(uartSubCmd); // todo this only sets runtimeVolumeState = volume; need to actually do something w that
                // setRadioVolume(getCurrentVolume());
                // pi_sfu_volume_set(SYSTEM_VOL_ID, getAudioTaperValue(getCurrentVolume()), -20);
            }
            else if (uartCmd == GraphSwitch)
            {
                addUartTraceEventToQueue(MODE_TRACE);
                pi_evt_push(&uartTraceEventTask);

                uint8_t graphNum = uartSubCmd;
                modeSwitch(graphNum);
            }
            else if (uartCmd == Bluetooth_uart)
            {
                LOG_PRINT("Pair bluetooth mode!\n");
            }
            else if (uartCmd == RadioBtnReset)
            {
                // sleepRadio();
                pi_time_wait_us(0.5E6);
                wakeUpRadio();
                pi_time_wait_us(0.5E6);
            }
            else if (uartCmd == MuteOn)
            {
                // sleepRadio();
                powerOffBoard();
            }
            else if (uartCmd == MuteOff)
            {
                uint8_t graphNum = uartSubCmd;
                // this will need to restart all peripherals
            }
            else if (uartCmd == RadioChannel)
            {
                uint8_t channelNum = uartSubCmd;
                changeRadioChannel(channelNum);
            }
            else if (uartCmd == Ack)
            {
                leftAckRx = uartSubCmd+1;
                pi_evt_cancel_delayed_us(&rxLeftAckTimeout); // Cancel timeout event
                pi_evt_push(&rxLeftAck);
            }
            else if (uartCmd == TdmVolumeConfig)
            {
                subMode = uartSubCmd;
                startNewSubMode(subMode);
            }
            else if (uartCmd == PowerStatus)
            {
                if (uartSubCmd == PowerOff)
                {
                    powerOffBoard();
                    sendUartH2H(PowerStatus, PowerOff); // send h2h message for board power off

                }
            }
            else if (uartCmd == UnhandledButtonPress)
            {
                LOG_PRINT("Unhandled button press.\n");
            }
            else if (uartCmd == RequestBootBatteryPercent)
            {
                // Respond with battery level if sensor is ready
                sendBootBattPercent();
            }
            else {  LOG_PRINT("ERROR, Unexpected Uart Cmd: %u\n", uartCmd); }

        }
    }
}
#endif

static void logCupBanner(void)
{
    #ifdef IS_LEFT_CUP
        LOG_PRINT("\n\t *** Elephant LEFT Cup ***\n");
        // Check in with watchdog early to prevent timeout during initialization
        watchdogCheckin(30E6);
    #else
        LOG_PRINT("\n\n\t *** Elephant RIGHT Cup ***\n\n");
    #endif
}

static void openClusterOrExit(struct pi_device *clusterDevice)
{
    struct pi_cluster_conf clusterConf;
    pi_cluster_conf_init(&clusterConf);
    clusterConf.cc_stack_size = STACK_SIZE;
    clusterConf.scratch_size  = 8 * SLAVE_STACK_SIZE;
    clusterConf.id = 0;
    clusterConf.icache_conf = PI_CLUSTER_MASTER_CORE_ICACHE_ENABLE |
                              PI_CLUSTER_ICACHE_PREFETCH_ENABLE |
                              PI_CLUSTER_ICACHE_ENABLE;

    pi_open_from_conf(clusterDevice, &clusterConf);
    if (pi_cluster_open(clusterDevice))
    {
        LOG_PRINT("Cluster open failed !\n\r");
        pmsis_exit(PI_FAIL);
    }
}

static void configurePerformanceSettings(void)
{
    pi_freq_set(PI_FREQ_DOMAIN_CL,     150000000);
    pi_freq_set(PI_FREQ_DOMAIN_FC,     150000000);
    pi_freq_set(PI_FREQ_DOMAIN_PERIPH, 150000000);
    pi_freq_set(PI_FREQ_DOMAIN_SFU,    150000000);
    pi_pmu_voltage_set(PI_PMU_VOLTAGE_DOMAIN_CHIP, 800);

    pi_time_wait_us(30000);
    LOG_PRINT("Hello again!\n");
}

static void prepareClusterTask(struct pi_device *clusterDevice, struct pi_cluster_task *clusterTask)
{
    pi_cluster_task(clusterTask, (void (*)(void *))elevearAancProcessClusterTask, NULL);
    void *stacks = pi_cl_l1_scratch_alloc(clusterDevice, clusterTask, 8 * SLAVE_STACK_SIZE);
    pi_cluster_task_stacks(clusterTask, stacks, SLAVE_STACK_SIZE);
}

static void openSfuDeviceAndGraphs(void)
{
    pi_sfu_conf_t conf = { .sfu_frequency = 150000000 };
    if (pi_sfu_open(&conf))
    {
        LOG_PRINT("ERROR: SFU device open failed\n");
    }

    int32_t common_rg_id = 0;

    #ifdef IS_LEFT_CUP
        pi_sfu_graph_t *local_tdm_graph = pi_sfu_graph_open_in_group(&SFU_RTD(AdcLeft), 0, NULL);
    #else
        pi_sfu_graph_t *local_tdm_graph = pi_sfu_graph_open_in_group(&SFU_RTD(AdcRight), 0, NULL);
    #endif
    if (local_tdm_graph == NULL)
    {
        LOG_PRINT("ERROR: Failed to open TDM graph\n");
    }
    else
    {
        set_tdm_graph(local_tdm_graph);
    }

    pi_sfu_graph_t *anc_graph = pi_sfu_graph_open_in_group(&SFU_RTD(AncG), 0, &common_rg_id);
    if (anc_graph == NULL)
    {
        LOG_PRINT("ERROR: SFU graph open failed\n");
    }
    else
    {
        set_graph_ctx(ANC_GRAPH, anc_graph);
    }

    pi_sfu_graph_t *trans_graph = pi_sfu_graph_open_in_group(&SFU_RTD(protectedTransparencyG), common_rg_id, NULL);
    if (trans_graph == NULL)
    {
        LOG_PRINT("ERROR: Failed to open transparency graph\n");
    }
    else
    {
        set_graph_ctx(TRANSPARENCY_GRAPH, trans_graph);
    }

    #ifdef IS_LEFT_CUP
        pi_sfu_graph_t *mic_graph = pi_sfu_graph_open_in_group(&SFU_RTD(LeftMicTestG), common_rg_id, NULL);
    #else
        pi_sfu_graph_t *mic_graph = pi_sfu_graph_open_in_group(&SFU_RTD(RightMicTestG), common_rg_id, NULL);
    #endif
    if (mic_graph == NULL)
    {
        LOG_PRINT("ERROR: Failed to open mic test graph\n");
    }
    else
    {
        set_graph_ctx(MIC_TEST_GRAPH, mic_graph);
    }

    setCurGraph(TRANSPARENCY_GRAPH);
    setPrevGraph(TRANSPARENCY_GRAPH);
}

static void configureAudioInterfaces(void)
{
    if (PI_OK != pi_sfu_audio_clock_set(CLK_AUD0, 1, 48000))            { LOG_PRINT("ERROR: CLK_AUD(0) NOT Set Up\n"); }
    if (PI_OK != pi_sfu_audio_clock_set(CLK_AUD1, 1, 12000))            { LOG_PRINT("ERROR: CLK_AUD(1) NOT Set Up\n"); }
    if (PI_OK != setup_pdm_stream(SAI_FB))                              { LOG_PRINT("ERROR: PDM Stream(0) NOT Set Up\n"); }
    if (PI_OK != setup_pdm_stream(SAI_FF_DAC))                          { LOG_PRINT("ERROR: PDM Stream(1) NOT Set Up\n"); }
    if (PI_OK != init_buffers())                                        { LOG_PRINT("ERROR: MEM Buffers NOT Set Up\n"); }

    // Initialize limiter and supporting processing stages
    initLimiter();
    initMultiRateMultiBandLimiter();

    if (PI_OK != bind_pdm_stream(SAI_FB))                               { LOG_PRINT("ERROR: FB Mic Binding Failed\n"); }
    if (PI_OK != bind_pdm_stream(SAI_FF_DAC))                           { LOG_PRINT("ERROR: FF/DAC Binding Failed\n"); }
    if (PI_OK != setup_mem_outs())                                      { LOG_PRINT("ERROR: MEM Outs NOT Set Up\n"); }
}

static void startAudioStreams(void)
{
    pi_i2s_ioctl(&sai_dev_pdm_ff_dac, PI_I2S_IOCTL_START, NULL);
    pi_i2s_ioctl(&sai_dev_pdm_fb, PI_I2S_IOCTL_START, NULL);
    pi_time_wait_us(30000);
}

pi_err_t initAudioSettings()
{
    pi_err_t err = PI_OK;               // Initializing error enum to PI_OK

    // Configuring and opening SFU Graph
    if(PI_OK != open_sfu())                                             { err =  PI_FAIL; LOG_PRINT("ERROR: SFU NOT Opened\n"); }

    // Setting audio clocks for synchronous SFU operation
    if (PI_OK != pi_sfu_audio_clock_set(CLK_AUD0, 1, 48000))            { err =  PI_FAIL; LOG_PRINT("ERROR: CLK_AUD(0) NOT Set Up\n"); }
    if (PI_OK != pi_sfu_audio_clock_set(CLK_AUD1, 1, 12000))            { err =  PI_FAIL; LOG_PRINT("ERROR: CLK_AUD(1) NOT Set Up\n"); }

    // Setting up PDM Streams
    if (PI_OK != setup_PDM_stream(SAI0))                                { err =  PI_FAIL; LOG_PRINT("ERROR: PDM Stream(0) NOT Set Up\n"); }
    if (PI_OK != setup_PDM_stream(SAI1))                                { err =  PI_FAIL; LOG_PRINT("ERROR: PDM Stream(1) NOT Set Up\n"); }

    // Initializing all mem buffers
    if (PI_OK != init_buffers())                                        { err =  PI_FAIL; LOG_PRINT("ERROR: MEM Buffers NOT Set Up\n"); }
    if (PI_OK != init_aanc_buffers())                                   { LOG_PRINT("ERROR: IO Buffers NOT Allocated\n"); }

    // Initializing limiter
    initLimiter();
    // Initialize limiter buffers, mixers, and associated biquad filters
    initMultiRateMultiBandLimiter();

    // Loading Graph file into the SFU
    // #ifdef IS_LEFT_CUP
    setCurGraph(ANC_GRAPH);
    // #else
    //     if(leftAckRx-1 == ANC_GRAPH)
    //     {
    //         setCurGraph(ANC_GRAPH);
    //     }
    //     else
    //     {
    //         setCurGraph(TRANSPARENCY_GRAPH);
    //     }
    // #endif

    #ifdef DENOISER
    setup_buffers_denoiser();
    #endif

    #if defined(WAKEWORD) && !defined(IS_LEFT_CUP)
    setup_buffers_wakeword();
    flag = 0;
    setIsBoomMicRoutedThroughTDM(1);
    #endif

    pi_evt_sig_init(&proc_task_pdmin);

    #if defined(IS_LEFT_CUP) && defined(COMPILE_WITH_TONES)
        pi_time_wait_us(2E6);
        pi_sfu_mem_port_t *stream_memin_port = pi_sfu_mem_port_get(getGraph(TDM_GRAPH), SFU_Name(AdcLeft, toneMemIn));
        voicePrompts(getGraph(TDM_GRAPH), stream_memin_port);
    #endif

    prepSFUForGraphSwitch(getGraph(CUR_GRAPH), getGraph(TDM_GRAPH));
    SFUStartNewGraph(getGraph(CUR_GRAPH), getGraph(TDM_GRAPH));

    LOG_PRINT("SFU Graph Loaded and I2S Started.\n");

    return err;
}

void mainCode(void *arg)
{
    LOG_PRINT("Entering mainCode.\n");
    pi_evt_sig_init(&main_exit_wait);

    bool bootupComplete = false;
    bool enableAdaptation = false;
    uint32_t currentSample = 0;
    uint8_t currentBuffer = 0;

    struct pi_device clusterDevice;
    openClusterOrExit(&clusterDevice);

    configurePerformanceSettings();

    struct pi_cluster_task clusterTask;
    prepareClusterTask(&clusterDevice, &clusterTask);

    // The right board will send a boot up message to the left board, and wait until it gets an ack back from the left board
    #if !defined(IS_LEFT_CUP) && !defined(IS_RIGHT_W_FAST_REF)
    initializeFlasherCallbacks();
    waitForLeftAck();
    LOG_PRINT("Communication with left board established\n");
    #endif
    pi_err_t err = PI_OK;               // Initializing error enum to PI_OK

    initPeripherals();
    initAudioSettings();

    pi_fll_ioctl(PI_FREQ_DOMAIN_FC, PI_FLL_IOCTL_DIV_SET, (void *) 1);
    elevearAancInit(getGraph(ANC_GRAPH), AncG_feedforwardFilter1);

    // #ifdef IS_LEFT_CUP
    //     triggerVoicePrompt(PowerOn_tone);
    //     triggerVoicePrompt(AncMode_tone);
    //     playBootBatteryTone();

    //     // triggerVoicePrompt(); // todo add power level tone

    //     watchdogCheckin(30E6);
    // #endif

    pi_evt_push(&systemSetupComplete);

    #ifdef IS_LEFT_CUP
        getBtSettings();
    #endif

        while (1) {
                    // pi_time_wait_us(100000);
                                                            pi_evt_wait(&outerMicOut.frameReadyEvent);
                                                            pi_evt_wait(&innerMicOut.frameReadyEvent);
                                                            printf("at least one sample complete\n");

                                                            //pi_fll_ioctl(PI_FREQ_DOMAIN_FC, PI_FLL_IOCTL_DIV_SET, (void *) 1);
                                                            pi_evt_sig_init(&outerMicOut.frameReadyEvent);
                                                            pi_evt_sig_init(&innerMicOut.frameReadyEvent);

                                                            float feedforwardSample = (float)(((int32_t *)outerMicOut.buffers[outerMicOut.bufferIdx ^ 1].data)[0]) / 2147483648.0f;
                                                            float feedbackSample = (float)(((int32_t *)innerMicOut.buffers[innerMicOut.bufferIdx ^ 1].data)[0]) / 2147483648.0f;

                                                            outerMicPingPongBuffer[currentBuffer][currentSample] = feedforwardSample;
                                                            innerMicPingPongBuffer[currentBuffer][currentSample] = feedbackSample;

                                                            currentSample++;

                                                            if (currentSample == FRAME_ADVANCE) {
                                                                currentSample = 0;

                                                                elevearAancClusterTaskCleanup();
                                                                elevearAancPrepareClusterTask(outerMicPingPongBuffer[currentBuffer], innerMicPingPongBuffer[currentBuffer], enableAdaptation);

                                                                pi_evt_t dummyTask;
                                                                pi_evt_sig_init(&dummyTask);

                                                                pi_cluster_send_task_to_cl_async(&clusterDevice, &clusterTask, &dummyTask);

                                                                currentBuffer ^= 1U;

                                                                if (++frameCounter == 375)
                                                                {
                                                                    // printf("Frame Advance has taken place\n\n");
                                                                    frameCounter = 0;
                                                                    #ifdef IS_LEFT_CUP
                                                                        watchdogCheckin(35E6);
                                                                    #endif
                                                                }
                                                            }

                                                            if (!bootupComplete && outerMicOut.bufferCnt >= 48000)
                                                            {
                                                                bootupComplete = true;
                                                                enableAdaptation = true;

                                                                // printf("boot complete\n");
                                                                // pi_perf_start();
                                                            }
                                                            else if (bootupComplete && outerMicOut.bufferCnt == 48000 + 240000)
                                                            {
                                                                // pi_perf_stop();
                                                                // float active_cycles = (float)pi_perf_read(PI_PERF_ACTIVE_CYCLES);
                                                                // float cycles = (float)pi_perf_read(PI_PERF_CYCLES);
                                                                // printf("After 10s run: %f active cycles / %f cycles, load: %.2f%%.\n", active_cycles, cycles, active_cycles / cycles * 100.0f);
                                                            }
    }

    return;
}

int main(void)
{
    #ifdef IS_LEFT_CUP

        #ifdef IS_4_5_BOARD
        initializeWatchdog();
        initializePowerCtrlHigh(); // Mode Button is pressed, that pulls the power latch low which powers the board. After boot, pull the power ctrl (gpio 35) high to keep the board powered. Then a mode button press only affects the gpio. TO power off, pull power_ctrl low.
        #endif
        LOG_PRINT("\n\t *** Elephant LEFT Cup ***\n");
    #else
        LOG_PRINT("\n\n\t *** Elephant RIGHT Cup ***\n\n");
        uartTraceEventInit();
    #endif

    pi_evt_sig_init(&systemSetupComplete);
    radioBootEvtHandler(FAL_EVT_ARM);   //init (Extra context for when it sequentially unlocked added in comment) (And what it blocks)
    radioChannelSelectEvtHandler(FAL_EVT_ARM);
    radioChannelSelectEvtHandler(FAL_EVT_UNBLOCK);
    configurePttThreadNotification(); // Need to set up ptt event before thread starts to avoid hang I believe?

	uartConfigure(0);
    
    #ifdef IS_LEFT_CUP
    #define numberOfThreads         NB_THREADS_LEFT_CUP
    #else
    #define numberOfThreads         NB_THREADS_RIGHT_CUP
    #endif

    void *thread_handler[numberOfThreads] = {0};
    char thread_name[numberOfThreads][20] = {0};
    thread_argument_t thread_arg[numberOfThreads] = {0};

    #ifdef IS_LEFT_CUP
        thread_handler[0] = pi_thread_create(mainCode,
        (void *) &thread_arg[0], thread_name[0],
        configMINIMAL_STACK_SIZE*8, tskIDLE_PRIORITY+(2));

        thread_handler[1] = pi_thread_create(leftUartRx,
            (void *) &thread_arg[1], thread_name[1],
            configMINIMAL_STACK_SIZE*8, tskIDLE_PRIORITY+(1));
        thread_handler[2] = pi_thread_create(pttAdaptiveADCLeftCup,
            (void *) &thread_arg[2], thread_name[2],
            configMINIMAL_STACK_SIZE*8, tskIDLE_PRIORITY+(1));
        thread_handler[3] = pi_thread_create(leftButtonHandler,
            (void *) &thread_arg[3], thread_name[3],
            configMINIMAL_STACK_SIZE*8, tskIDLE_PRIORITY+(1));
    #else
        thread_handler[0] = pi_thread_create(mainCode,
        (void *) &thread_arg[0], thread_name[0],
        configMINIMAL_STACK_SIZE*8, tskIDLE_PRIORITY+(2));

        thread_handler[1] = pi_thread_create(rightUartRx,
            (void *) &thread_arg[1], thread_name[1],
            configMINIMAL_STACK_SIZE*8, tskIDLE_PRIORITY+(1));

        thread_handler[2] = pi_thread_create(pttAdaptiveADCRightCup,
            (void *) &thread_arg[2], thread_name[2],
            configMINIMAL_STACK_SIZE*8, tskIDLE_PRIORITY+(1));

        thread_handler[3] = pi_thread_create(uartTraceEventThread,
            (void *) &thread_arg[3], thread_name[3],
            configMINIMAL_STACK_SIZE*8, tskIDLE_PRIORITY+(1));

        thread_handler[4] = pi_thread_create(expanderQuery,
            (void *) &thread_arg[4], thread_name[4],
            configMINIMAL_STACK_SIZE*8, tskIDLE_PRIORITY+(1));
    #endif

    for (uint8_t i = 0; i < numberOfThreads; i++)
    {
        pi_thread_start(thread_handler[i]);
    }

    /* Waiting for a specific thread before continuing */
    pi_thread_join(thread_handler[0]);
    LOG_PRINT("\"%s\" has finished. Continue.\n", thread_name[0]);

    /* Once you run all your tasks, wait for all your childs, delete them and suspend yourself
    * Your parent will then be able to know that you have finished and will delete you */
    for (uint8_t i = 0; i < numberOfThreads; i++)
    {
        pi_thread_join(thread_handler[i]);
        LOG_PRINT("Deleting %s\n", pi_thread_name_get(thread_handler[i]));
        pi_thread_delete(thread_handler[i]);
    }

    LOG_PRINT("Exiting\n");
    return 0;  
}
