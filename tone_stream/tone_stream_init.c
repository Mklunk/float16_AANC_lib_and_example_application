/* 
 * This file is licenced under the Apache version 2 licence.
 * A full copy of the licence may be found at: 
 * https://www.apache.org/licenses/LICENSE-2.0.html.
 *
*  Redistribution and use in source and binary forms, with or without
* modification, are permitted provided that the following conditions are met:
*
* 1. Redistributions of source code must retain the above licence notice,
* this list of conditions and the following disclaimer.
* 2. Redistributions in binary form must reproduce the above licence
* notice, this list of conditions and the following disclaimer in the
* documentation and/or other materials provided with the distribution.
* 3. Neither the name of GreenWaves Technologies SAS nor the names of its
* contributors may be used to endorse or promote products derived from
* this software without specific prior written permission.

* THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
* AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
* IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
* ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS BE
* LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
* CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
* SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
* INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
* CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
* ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
* POSSIBILITY OF SUCH DAMAGE.
**/


#include "pmsis.h"
#include "tone_stream.h"
#include "fal_logging.h"

int g_nb_button = TotalNumberOfTones;
// this is for triggers
pi_evt_t g_button_callbacks[TotalNumberOfTones];
// this is for end signal
pi_evt_t g_button_callbacks_end[TotalNumberOfTones];
// file name are 16 bytes max
char *g_tone_name[TotalNumberOfTones];
pi_fs_file_t *g_aio[TotalNumberOfTones];

pi_device_t rd_fs;

// Lock implementation (private to this file, accessed via helper functions)
static volatile uint8_t toneGraphLock;

void toneGraphLock_acquire(void)
{
    uint32_t irq_state;
    while (1) {
        while (toneGraphLock) {
            pi_time_wait_us(10000);
        }
        irq_state = pi_irq_disable();
        if (!toneGraphLock) {
            toneGraphLock = 1;
            pi_irq_restore(irq_state);
            break;
        }
        pi_irq_restore(irq_state);
        pi_time_wait_us(1000);
    }
}

void toneGraphLock_release(void)
{
    uint32_t irq_state = pi_irq_disable();
    toneGraphLock = 0;
    pi_irq_restore(irq_state);
}

static void cb_end_print(void *arg)
{
    // printf("Callback for end of tone stream\n");
    pi_evt_push(&toneCompleteEvt);
    return;
}

// TODO: this is just a test init, replace with a real init in button logic
void test_init(void)
{
    g_tone_name[AncMode_tone] = "noiseCancel.bin";
    pi_evt_callback_no_irq_init(&g_button_callbacks_end[AncMode_tone], cb_end_print, NULL);

    g_tone_name[TransparencyMode_tone] = "transparency.bin";
    pi_evt_callback_no_irq_init(&g_button_callbacks_end[TransparencyMode_tone], cb_end_print, NULL);

    g_tone_name[RadioChannelSelection_tone] = "chSel.bin";
    // g_tone_name[RadioChannelSelection_tone] = "channelSelect.bin";
    pi_evt_callback_no_irq_init(&g_button_callbacks_end[RadioChannelSelection_tone], cb_end_print, NULL);

    g_tone_name[CommsSelection_tone] = "commSel.bin";
    pi_evt_callback_no_irq_init(&g_button_callbacks_end[CommsSelection_tone], cb_end_print, NULL);

    g_tone_name[PowerOn_tone] = "powerOn.bin";
    pi_evt_callback_no_irq_init(&g_button_callbacks_end[PowerOn_tone], cb_end_print, NULL);

    g_tone_name[PowerOff_tone] = "powerOff.bin";
    pi_evt_callback_no_irq_init(&g_button_callbacks_end[PowerOff_tone], cb_end_print, NULL);

    g_tone_name[ExitingMenu_tone] = "exitMenu.bin";
    pi_evt_callback_no_irq_init(&g_button_callbacks_end[ExitingMenu_tone], cb_end_print, NULL);

    g_tone_name[BtOn_tone] = "bt.bin";
    pi_evt_callback_no_irq_init(&g_button_callbacks_end[BtOn_tone], cb_end_print, NULL);

    g_tone_name[RadioOn_tone] = "intRad.bin";
    pi_evt_callback_no_irq_init(&g_button_callbacks_end[RadioOn_tone], cb_end_print, NULL);

    g_tone_name[ExtRadioOn_tone] = "extRad.bin";
    pi_evt_callback_no_irq_init(&g_button_callbacks_end[ExtRadioOn_tone], cb_end_print, NULL);

    g_tone_name[AllOn_tone] = "allComms.bin";
    pi_evt_callback_no_irq_init(&g_button_callbacks_end[AllOn_tone], cb_end_print, NULL);

    g_tone_name[RadioChannel1_tone] = "1.bin";
    pi_evt_callback_no_irq_init(&g_button_callbacks_end[RadioChannel1_tone], cb_end_print, NULL);

    g_tone_name[RadioChannel2_tone] = "2.bin";
    pi_evt_callback_no_irq_init(&g_button_callbacks_end[RadioChannel2_tone], cb_end_print, NULL);

    g_tone_name[RadioChannel3_tone] = "3.bin";
    pi_evt_callback_no_irq_init(&g_button_callbacks_end[RadioChannel3_tone], cb_end_print, NULL);

    g_tone_name[RadioChannel4_tone] = "4.bin";
    pi_evt_callback_no_irq_init(&g_button_callbacks_end[RadioChannel4_tone], cb_end_print, NULL);

    g_tone_name[RadioChannel5_tone] = "5.bin";
    pi_evt_callback_no_irq_init(&g_button_callbacks_end[RadioChannel5_tone], cb_end_print, NULL);

    g_tone_name[RadioChannel6_tone] = "6.bin";
    pi_evt_callback_no_irq_init(&g_button_callbacks_end[RadioChannel6_tone], cb_end_print, NULL);

    g_tone_name[RadioChannel7_tone] = "7.bin";
    pi_evt_callback_no_irq_init(&g_button_callbacks_end[RadioChannel7_tone], cb_end_print, NULL);

    g_tone_name[RadioChannel8_tone] = "8.bin";
    pi_evt_callback_no_irq_init(&g_button_callbacks_end[RadioChannel8_tone], cb_end_print, NULL);
    
    g_tone_name[PttStart] = "startPtt.bin";
    pi_evt_callback_no_irq_init(&g_button_callbacks_end[PttStart], cb_end_print, NULL);

    g_tone_name[PttEnd] = "endPtt.bin";
    pi_evt_callback_no_irq_init(&g_button_callbacks_end[PttEnd], cb_end_print, NULL);

    g_tone_name[PercentLowBattery] = "lowBattery.bin";
    pi_evt_callback_no_irq_init(&g_button_callbacks_end[PercentLowBattery], cb_end_print, NULL);

    g_tone_name[Percent25] = "25Percent.bin";
    pi_evt_callback_no_irq_init(&g_button_callbacks_end[Percent25], cb_end_print, NULL);

    g_tone_name[Percent50] = "50Percent.bin";
    pi_evt_callback_no_irq_init(&g_button_callbacks_end[Percent50], cb_end_print, NULL);

    g_tone_name[PercentFullCharge] = "fullCharge.bin";
    pi_evt_callback_no_irq_init(&g_button_callbacks_end[PercentFullCharge], cb_end_print, NULL);

    g_tone_name[Lead_tone] = "lead.bin";
    pi_evt_callback_no_irq_init(&g_button_callbacks_end[Lead_tone], cb_end_print, NULL);   
    
    g_tone_name[Wingwalker_tone] = "wingwalker.bin";
    pi_evt_callback_no_irq_init(&g_button_callbacks_end[Wingwalker_tone], cb_end_print, NULL);   

    // g_tone_name[] = ".bin";
    // pi_evt_callback_no_irq_init(&g_button_callbacks_end[], cb_end_print, NULL);   
}

int voicePrompts(pi_sfu_graph_t *graph, pi_sfu_mem_port_t *mem_in)
{
    test_init();
    struct pi_readfs_conf conf;
    pi_readfs_conf_init(&conf);

    conf.fs.partition_name = "readfs_mram";
    pi_open_from_conf(&rd_fs, &conf);

    if (pi_fs_mount(&rd_fs))
        return -1;

    for(int i = 0; i < g_nb_button; i++)
    {
        g_aio[i] = pi_fs_open(&rd_fs, g_tone_name[i], 0);
    }

    // Initialize lock to protect tone playback and graph switching
    toneGraphLock = 0;

    return tone_stream_init(g_button_callbacks_end, g_button_callbacks,
            g_aio,
            mem_in,
            graph,
            g_nb_button);
}

// This function is a test, evt push should be implemented inside button
// callbacks
void voicePromptsTestTrigger(void)
{
    // this should go inside a button callback
    pi_evt_push(&g_button_callbacks[1]);
}

void triggerVoicePrompt(uint8_t voicePrompt)
{
    #if defined(IS_LEFT_CUP) && defined(COMPILE_WITH_TONES)
    // Acquire lock to prevent graph switches during tone playback
    toneGraphLock_acquire();

    pi_evt_sig_init(&toneCompleteEvt);
    pi_evt_push(&g_button_callbacks[voicePrompt]);
    pi_evt_wait(&toneCompleteEvt);

    // Release lock
    toneGraphLock_release();
    #endif
}
