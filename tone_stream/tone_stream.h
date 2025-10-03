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
#pragma once
#include "pmsis.h"
#include "sfu_pmsis_runtime.h"

// NB of preload buf
#define TONE_STREAM_NB_PRELOAD 2
// Size of buf, make it so that cnt*size falls back on a 16 byte aligned value
#define TONE_STREAM_SAMPLE_CNT 32
#define TONE_STREAM_SAMPLE_SIZE 2

pi_evt_t toneCompleteEvt;

// Lock management functions to protect tone playback and graph switching from interfering.
// Graph switches reconfigure the SFU which can corrupt in-progress tone playback.
void toneGraphLock_acquire(void);
void toneGraphLock_release(void);

typedef uint8_t ToneEnum;
enum {
        AncMode_tone = 0,
        TransparencyMode_tone,
        RadioChannelSelection_tone,
        CommsSelection_tone,
        PowerOn_tone,
        PowerOff_tone,
        ExitingMenu_tone,
        BtOn_tone,
        RadioOn_tone,
        ExtRadioOn_tone,
        AllOn_tone,
        RadioChannel1_tone,
        RadioChannel2_tone,
        RadioChannel3_tone,
        RadioChannel4_tone,
        RadioChannel5_tone,
        RadioChannel6_tone,
        RadioChannel7_tone,
        RadioChannel8_tone,
        PttStart,
        PttEnd,
        PercentLowBattery,
        Percent25,
        Percent50,
        PercentFullCharge,
        Lead_tone,
        Wingwalker_tone,
        TotalNumberOfTones
};

typedef struct {
    // Buffers for mem in
    pi_sfu_buffer_t in_buf[TONE_STREAM_NB_PRELOAD];
    int buf_id;
    // Graph and port 
    pi_sfu_mem_port_t *port;
    pi_sfu_graph_t *graph;
    // callback to be called at the end of the stream
    pi_evt_t *end_cb;
    // filesystem storage, aio is given by init, fs_evt needs to be kept here
    pi_fs_file_t *aio;
    pi_evt_t fs_evt;
    pi_evt_t mem_evt;
    int done;
    uint8_t toneNum;
} tone_stream_t;

/* This function attaches the start of transfer to the given callback */

/* This function activates a tone stream
 *
 * Input:
 *    end_cb : callback to be called when audio file is finished
 *    trigger_cb: callback to be used to trigger this file read
 *    mem_in: the mem_in port to stream to
 *    audio_file: the audio file descriptor
 */

int tone_stream_add(pi_evt_t *end_cb, pi_evt_t *trigger_cb,
        pi_fs_file_t *audio_file,
        pi_sfu_mem_port_t *mem_in,
        pi_sfu_graph_t *graph,
        uint8_t toneNumber);

/*
 * This function allows playing an audio file, via a given mem in.
 * Note:
 *  The mem in must be on a non blocking path, else the graph will hang when
 *  no audio is being played
 * Input:
 *    end_cb : callback to be called when audio file is finished
 *    trigger_cb: callback to be used to trigger this file read
 *    mem_in: the mem_in port to stream to
 *    audio_file: the audio file descriptor
 */
int tone_stream_init(pi_evt_t *end_cb, pi_evt_t *trigger_cb,
        pi_fs_file_t **audio_file,
        pi_sfu_mem_port_t *mem_in,
        pi_sfu_graph_t *graph,
        int stream_nb);


// FIXME: This function is a test, evt push should be implemented inside button
// callbacks
int voicePrompts(pi_sfu_graph_t *graph, pi_sfu_mem_port_t *mem_in);
void voicePromptsTestTrigger(void);
void triggerVoicePrompt(uint8_t voicePrompt);
