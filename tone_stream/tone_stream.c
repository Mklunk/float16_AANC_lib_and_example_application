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

// event to be ignored
pi_evt_t none_evt;

tone_stream_t tones[TotalNumberOfTones];

static void tone_stream_mem_in_cb(void *arg);
static void tone_fs_cb(void *arg);

static void tone_fs_cb(void *arg)
{
    tone_stream_t *tone = (tone_stream_t*)arg;
    // printf("tonefsCb\n");
    // we will ignore this event from now on
    pi_evt_sig_init(&tone->fs_evt);
    // start sfu transfer
    tone->done = 0;
    for(int i = 0; i < TONE_STREAM_NB_PRELOAD; i++)
    {
        pi_sfu_enqueue(tone->graph, tone->port, &tone->in_buf[i]);
    }
}

static void tone_stream_start_cb(void *arg)
{
    tone_stream_t *tone = (tone_stream_t*)arg;
    // printf("tonestreamstart %d\n", tone->toneNum);
    // we will just use the callback here to start after we have finished
    // reading
    pi_evt_sig_init(&none_evt);
    // only needed for first time, we start after first two bufs are rdy
    pi_evt_callback_no_irq_init(&tone->fs_evt, tone_fs_cb, (void*)tone);
    // start reading to setup the buffers
    pi_fs_read_async(tone->aio, tone->in_buf[0].data, 
            TONE_STREAM_SAMPLE_SIZE*TONE_STREAM_SAMPLE_CNT, &none_evt);
    pi_fs_read_async(tone->aio, tone->in_buf[1].data, 
            TONE_STREAM_SAMPLE_SIZE*TONE_STREAM_SAMPLE_CNT, &tone->fs_evt);
}

static void tone_stream_mem_in_cb(void *arg)
{
    tone_stream_t *tone = (tone_stream_t*)arg;
    // reload a buffer and launch a flash transfer to recharge the other buffer
    int id = tone->buf_id;
    
    // simply read next chunk into that buffer
    if(!tone->done)
    {
        uint32_t rd_size = pi_fs_read_async(tone->aio, tone->in_buf[id].data,
                TONE_STREAM_SAMPLE_SIZE*TONE_STREAM_SAMPLE_CNT, &tone->fs_evt);
        // last buffer
        if(!rd_size)
        {
            tone->done = 1;
            pi_evt_push(tone->end_cb);
            pi_fs_seek(tone->aio,0);
            return;
        }
        pi_sfu_enqueue(tone->graph, tone->port, &tone->in_buf[id]);
        tone->buf_id = (tone->buf_id+1) % TONE_STREAM_NB_PRELOAD;
    }
}

int tone_stream_add(pi_evt_t *end_cb, pi_evt_t *trigger_cb,
        pi_fs_file_t *audio_file,
        pi_sfu_mem_port_t *mem_in,
        pi_sfu_graph_t *graph,
        uint8_t toneNumber)
{
    // tone_stream_t *tone = pi_l2_malloc(sizeof(tone_stream_t));
    // if(!tone)
    // {
    //     printf("[%s] failed to alloc tone structure\n",__func__);
    //     return -1;
    // }
    tones[toneNumber].end_cb = end_cb;
    tones[toneNumber].graph = graph;
    tones[toneNumber].port = mem_in;
    tones[toneNumber].aio = audio_file;
    tones[toneNumber].buf_id = 0;
    tones[toneNumber].toneNum = toneNumber;

    // prepare buffers
    for (uint32_t i = 0; i < TONE_STREAM_NB_PRELOAD; i++)
    {
        void *buf_data = pi_l2_malloc(TONE_STREAM_SAMPLE_CNT * TONE_STREAM_SAMPLE_SIZE);
        if(buf_data == NULL){
            LOG_PRINT("[%s] failed to alloc buffer\n",__func__);
            return -1;
        }
        pi_sfu_buffer_init(&tones[toneNumber].in_buf[i], buf_data,
                TONE_STREAM_SAMPLE_CNT, TONE_STREAM_SAMPLE_SIZE);
    }
    pi_evt_callback_no_irq_init(&tones[toneNumber].mem_evt, tone_stream_mem_in_cb, (void *)&tones[toneNumber]);
    for (uint32_t i = 0; i < TONE_STREAM_NB_PRELOAD; i++)
    {
        tones[toneNumber].in_buf[i].task = &tones[toneNumber].mem_evt;
    }
    // finally wire the trigger and mem in callback
    pi_evt_callback_no_irq_init(trigger_cb, tone_stream_start_cb, (void*)&tones[toneNumber]);
    return 0;
}

int tone_stream_init(pi_evt_t *end_cb, pi_evt_t *trigger_cb,
        pi_fs_file_t **audio_file,
        pi_sfu_mem_port_t *mem_in,
        pi_sfu_graph_t *graph,
        int stream_nb)
{
    for(int i =0; i < stream_nb; i++)
    {
        if(tone_stream_add(&end_cb[i],&trigger_cb[i], audio_file[i],
                mem_in, graph, i))
        {
            return -1;
        }
    }
    return 0;
}
