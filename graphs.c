#include "graphs.h"
#include "configurations.h"
#include "anc_fc.h"
#include "uartConfig.h"
#include "volume.h"
#include "audioPeriphriels.h"
#include "fal_limiter.h"

graph_ctx graph0;
graph_ctx graph1;
graph_ctx graph2;
pi_sfu_graph_t* tdm_graph; // SFU tdm_graph instance.
graph_ctx* curGraph = NULL;
graph_ctx* prevGraph = NULL;
int32_t input_stream_id[8]  = {-1}; 
int32_t output_stream_id[8]  = {-1}; 

// TDM MEM_IN/OUT Variables
pi_sfu_buffer_t tdm_out_buffers[PORT_MEMOUT_NUMBER][NB_BUFFERS];
pi_evt_t tdm_mem_out_task[PORT_MEMOUT_NUMBER];
pi_sfu_mem_port_t *tdm_memout_port[PORT_MEMOUT_NUMBER];
pi_sfu_buffer_t tdm_in_buffers[PORT_MEMIN_NUMBER][NB_BUFFERS];
pi_evt_t tdm_mem_in_task[PORT_MEMIN_NUMBER];
pi_sfu_mem_port_t *tdm_memin_port[MODES_NUMBER][PORT_MEMIN_NUMBER];
// Current buffer idx (buffer that is currently in the tranfer)
int tdm_out_buff_idx[PORT_MEMOUT_NUMBER] = {0};
int tdm_in_buff_idx[PORT_MEMIN_NUMBER] = {0};

// Left tester code mic test to adcL graph
pi_sfu_buffer_t testerMic_out_buffers[NB_BUFFERS];
pi_evt_t testerMic_mem_out_task;
pi_sfu_mem_port_t *testerMic_memout_port;
pi_sfu_buffer_t testerMic_in_buffers[NB_BUFFERS];
pi_evt_t testerMic_mem_in_task;
pi_sfu_mem_port_t *testerMic_memin_port;
// Current buffer idx (pingpong buffer that is currently in the tranfer)
int testerMic_out_buff_idx = 0;
int testerMic_in_buff_idx = 0;

// ANC MEM_IN/OUT Variables
pi_sfu_buffer_t anc_out_buffers[NB_BUFFERS];
pi_evt_t anc_out_task;
pi_sfu_mem_port_t * anc_memout_port;
int anc_out_buffer_idx = 0;

// AANC MEM_OUT Variables
AancSfuMemOut aancOuterMicOut;
AancSfuMemOut aancInnerMicOut;

// Counter for interrupt handler calls
volatile uint32_t aanc_interrupt_call_count = 0;

pi_sfu_mem_port_t *denoise_memout_port; // Memory port context
pi_sfu_mem_port_t *denoise_memin_port;

// List of buffer lists (a list for each output port)
pi_sfu_buffer_t denoise_pdmin_buff[NB_BUFF_IN];
pi_sfu_buffer_t denoise_pdmout_buff[NB_BUFF_OUT];

pi_sfu_buffer_t skip_denoise_pdmin_buff[NB_BUFF_IN];
pi_sfu_buffer_t skip_denoise_pdmout_buff[NB_BUFF_OUT];

uint32_t denoise_pdmin_buff_idx = 0;
uint32_t denoise_pdmout_buff_idx = 0;

pi_evt_t denoise_mem_out_task;
pi_evt_t denoise_mem_in_task;

#if defined(DENOISER)
int boomMicRoutedThroughTDM = 0;
#elif defined(WAKEWORD) && !defined(IS_LEFT_CUP)
int boomMicRoutedThroughTDM = 0; 
#elif defined(AANC)
int boomMicRoutedThroughTDM = 0;
#else
int boomMicRoutedThroughTDM = 1;
#endif

#define SPEAKER_PORT        (1)
#define AUDIO_CABLE_PORT    (0)

#define TDM_Graph_Port      (SPEAKER_PORT)
#define MODE_Graph_Port     (AUDIO_CABLE_PORT)

void setIsBoomMicRoutedThroughTDM(uint8_t isRouted)
{
    boomMicRoutedThroughTDM = isRouted;
}

uint8_t getIsBoomMicRoutedThroughTDM()
{
    return boomMicRoutedThroughTDM;
}

graph_ctx* getGraphCtx(uint8_t graphNum)
{
    switch (graphNum)
    {
    case ANC_GRAPH:
        return &graph0;
        break;
    case TRANSPARENCY_GRAPH:
        return &graph1;
        break;
    case MIC_TEST_GRAPH:
        return &graph2;
        break;
    default:
        return NULL;
        break;
    }
}

pi_sfu_graph_t* getGraph(uint8_t graphNum)
{
    switch (graphNum)
    {
    case ANC_GRAPH:
        return graph0.graph;
        break;
    case TRANSPARENCY_GRAPH:
        return graph1.graph;
        break;
    case MIC_TEST_GRAPH:
        return graph2.graph;
        break;
    case TDM_GRAPH:
        return tdm_graph;
        break;
    case CUR_GRAPH:
        return curGraph->graph;
        break;
    case PREV_GRAPH:
        return prevGraph->graph;
        break;
    default:
        return NULL;
        break;
    }
}

void setCurGraph(uint8_t newGraph)
{
    curGraph = getGraphCtx(newGraph);
}

void setPrevGraph(uint8_t oldGraph)
{
    prevGraph = getGraphCtx(oldGraph);
}

void set_graph_ctx(uint8_t graphNum, pi_sfu_graph_t *graph)
{
    graph_ctx *ctx = getGraphCtx(graphNum);

    if (ctx != NULL)
    {
        ctx->graphNum = graphNum;
        ctx->graph = graph;
    }
}

void set_tdm_graph(pi_sfu_graph_t *graph)
{
    tdm_graph = graph;
}

// OPENING SFU
pi_err_t open_sfu()
{
    pi_err_t err = PI_OK;
    pi_sfu_conf_t sfu_conf = { .sfu_frequency= 0};

    if(PI_OK != pi_sfu_open(&sfu_conf)) {
        LOG_PRINT("Failed to open SFU\n");
        return PI_FAIL;
    }

    int32_t common_rg_id = 0;

    // Select Graph 1:
    #ifdef IS_LEFT_CUP
        tdm_graph = pi_sfu_graph_open_in_group(&SFU_RTD(AdcLeft), 0, NULL);
    #else

        tdm_graph = pi_sfu_graph_open_in_group(&SFU_RTD(AdcRight), 0, NULL);
    #endif
        graph0.graph = pi_sfu_graph_open_in_group(&SFU_RTD(AncG), 0, &common_rg_id);           graph0.graphNum = 0;
    
    // Select Graph 2:
    graph1.graph = pi_sfu_graph_open_in_group(&SFU_RTD(protectedTransparencyG), common_rg_id, NULL);   graph1.graphNum = 1;

    // Selecting Graph 3: (This Graph is being used for microphone testing/validation)
    #ifdef IS_LEFT_CUP
        graph2.graph = pi_sfu_graph_open_in_group(&SFU_RTD(LeftMicTestG), common_rg_id, NULL);   graph2.graphNum = 2;
    #else
        graph2.graph = pi_sfu_graph_open_in_group(&SFU_RTD(RightMicTestG), common_rg_id, NULL);   graph2.graphNum = 2;
    #endif

    if(NULL == tdm_graph) {
        LOG_PRINT("Failed to open tdm Graph\n");
        return PI_FAIL;
    }
    if(NULL == graph0.graph) {
        LOG_PRINT("Failed to open graph0\n");
        return PI_FAIL;
    }
    if(NULL == graph1.graph) {
        LOG_PRINT("Failed to open graph1\n");
        return PI_FAIL;
    }

    if(NULL == graph2.graph) {
        LOG_PRINT("Failed to open graph1\n");
        return PI_FAIL;
    }

    return err;
}

void switchGraph()
{
    // TODO: in future make this an enum that switchGraph() flips through.
    if(curGraph->graphNum == graph1.graphNum || curGraph->graphNum == graph2.graphNum)
    {
        if (curGraph->graphNum == graph2.graphNum)
        {
            prevGraph = &graph2;
        }
        else 
        {
            prevGraph = &graph1;
        }

        curGraph = &graph0;
    }
    else
    {
        prevGraph = &graph0;
        curGraph = &graph1;
    }
    // LOG_PRINT("graphNum: %u\n", curGraph->graphNum);
}

int getCurGraphNum()
{
    if (curGraph == NULL)
    {
        return 0;
    }
    else
    {
        return curGraph->graphNum;
    }
}

static void handle_mem_out_end(void * arg)
{
    int port = (int)arg;
    
    pi_sfu_enqueue(tdm_graph, tdm_memout_port[port], &tdm_out_buffers[port][tdm_out_buff_idx[port]]);
    tdm_out_buff_idx[port] = !tdm_out_buff_idx[port];

    memcpy(tdm_in_buffers[port][!tdm_in_buff_idx[port]].data, tdm_out_buffers[port][!tdm_out_buff_idx[port]].data, sizeof(float) * SAMPLE_COUNT);
}

static void testerMic_handle_mem_out_end(void * arg)
{    
    pi_sfu_enqueue(curGraph->graph, testerMic_memout_port, &testerMic_out_buffers[testerMic_out_buff_idx]);
    testerMic_out_buff_idx = !testerMic_out_buff_idx;

    memcpy(testerMic_in_buffers[!testerMic_in_buff_idx].data, testerMic_out_buffers[!testerMic_out_buff_idx].data, sizeof(float) * SAMPLE_COUNT);
}

static void handle_mem_in_end(void *arg)
{
    int port = (int)arg;
    // Enqueue next buffer
    pi_sfu_enqueue(curGraph->graph, tdm_memin_port[curGraph->graphNum][port], &tdm_in_buffers[port][tdm_in_buff_idx[port]]);
    tdm_in_buff_idx[port] = !tdm_in_buff_idx[port];
}

static void testerMic_handle_mem_in_end(void *arg)
{
    pi_sfu_enqueue(tdm_graph, testerMic_memin_port, &testerMic_in_buffers[testerMic_in_buff_idx]);
    testerMic_in_buff_idx = !testerMic_in_buff_idx;
}

void init_anc_buffers()
{
    // Allocating output buffers
    for (int i = 0; i < NB_BUFFERS; i++)
    {
        void *data = pi_l2_malloc(ANC_BUFFER_SIZE * sizeof(int));

        if (data == NULL) {
            LOG_PRINT("Error allocating l2 spave for output buffers.\n");
        };
        pi_sfu_buffer_init(&anc_out_buffers[i], data, ANC_BUFFER_SIZE, sizeof(int));
    }
}

static void aanc_sfu_mem_out_interrupt_handler(void *arg) {
    AancSfuMemOut *memOut = (AancSfuMemOut *)arg;

    // Enqueue next buffer
    pi_sfu_enqueue(getGraph(CUR_GRAPH), memOut->port, &memOut->buffers[memOut->bufferIdx]);

    // Update counters
    memOut->bufferCnt++;
    memOut->bufferIdx ^= 1;
    aanc_interrupt_call_count++;

    pi_evt_push_from_irq(&memOut->frameReadyEvent);
}

static pi_err_t retrieve_aanc_mem_ports(void)
{
    // Get port references for aancOuterMicOut
    if (getCurGraphNum() == ANC_GRAPH) {
        aancOuterMicOut.port = pi_sfu_mem_port_get(getGraph(CUR_GRAPH), AncG_outerMicMemOut1);
    } else if (getCurGraphNum() == TRANSPARENCY_GRAPH) {
        aancOuterMicOut.port = pi_sfu_mem_port_get(getGraph(CUR_GRAPH), protectedTransparencyG_outerMicMemOut1);
    }
    if (aancOuterMicOut.port == NULL) {
        LOG_PRINT("Failed to get mem port references for aancOuterMicOut\n");
        return PI_FAIL;
    }

    // Get port references for aancInnerMicOut
    if (getCurGraphNum() == ANC_GRAPH) {
        aancInnerMicOut.port = pi_sfu_mem_port_get(getGraph(CUR_GRAPH), AncG_innerMicMemOut1);
    } else if (getCurGraphNum() == TRANSPARENCY_GRAPH) {
        aancInnerMicOut.port = pi_sfu_mem_port_get(getGraph(CUR_GRAPH), protectedTransparencyG_innerMicMemOut1);
    }
    if (aancInnerMicOut.port == NULL) {
        LOG_PRINT("Failed to get mem port references for aancInnerMicOut\n");
        return PI_FAIL;
    }

    return PI_OK;
}

pi_err_t init_aanc_buffers(void)
{
    pi_err_t err = PI_OK;               // Initializing error enum to PI_OK

    // AANC outerMicOut buf init
    for (uint32_t i = 0; i < 2; i++)
    {
        void *buf_data = pi_l2_malloc(1 * sizeof(int32_t));
        if(buf_data == NULL){
            LOG_PRINT("ERROR: Allocating buffer AANC outerMicOut\n");
            err =  PI_FAIL;
        }
        pi_sfu_buffer_init(&aancOuterMicOut.buffers[i], buf_data, 1, sizeof(int32_t));
    }

    // AANC innerMicOut buf init
    for (uint32_t i = 0; i < 2; i++)
    {
        void *buf_data = pi_l2_malloc(1 * sizeof(int32_t));
        if(buf_data == NULL){
            LOG_PRINT("ERROR: Allocating buffer AANC innerMicOut\n");
            err =  PI_FAIL;
        }
        pi_sfu_buffer_init(&aancInnerMicOut.buffers[i], buf_data, 1, sizeof(int32_t));
    }

    // Initialize frame ready signalers before IRQ callbacks push events
    pi_evt_sig_init(&aancOuterMicOut.frameReadyEvent);
    pi_evt_sig_init(&aancInnerMicOut.frameReadyEvent);

    // AANC outerMicOut set callback
    pi_evt_callback_irq_init(&aancOuterMicOut.sfuOutEvent, aanc_sfu_mem_out_interrupt_handler, &aancOuterMicOut);
    for (uint32_t i = 0; i < 2; i++)
    {
        aancOuterMicOut.buffers[i].task = &aancOuterMicOut.sfuOutEvent;
    }

    // AANC innerMicOut set callback
    pi_evt_callback_irq_init(&aancInnerMicOut.sfuOutEvent, aanc_sfu_mem_out_interrupt_handler, &aancInnerMicOut);
    for (uint32_t i = 0; i < 2; i++)
    {
        aancInnerMicOut.buffers[i].task = &aancInnerMicOut.sfuOutEvent;
    }

    // Initialize buffer index and count
    aancOuterMicOut.bufferIdx = 0;
    aancOuterMicOut.bufferCnt = 0;
    aancInnerMicOut.bufferIdx = 0;
    aancInnerMicOut.bufferCnt = 0;

    retrieve_aanc_mem_ports();

    return err;
}

pi_err_t init_buffers()
{
    pi_err_t err = PI_OK;               // Initializing error enum to PI_OK

    // TDM MEM_OUT buf init
    for (uint32_t port = 0; port < PORT_MEMOUT_NUMBER; port++)
    {
        for (uint32_t bufidx = 0; bufidx < NB_BUFFERS; bufidx++)
        {
            void *buf_data = pi_l2_malloc(SAMPLE_COUNT * BUFF_SAMPLE_SIZE);
            if(buf_data == NULL){
                LOG_PRINT("ERROR: Allocating buffer TDM MEM_OUT");
                err =  PI_FAIL;
            }
            pi_sfu_buffer_init(&tdm_out_buffers[port][bufidx], buf_data, SAMPLE_COUNT, BUFF_SAMPLE_SIZE);
        }
    }

    // FG Test Mic MEM_OUT buf init // I think I only need this on one side?
    for (uint32_t bufidx = 0; bufidx < NB_BUFFERS; bufidx++)
    {
        void *buf_data = pi_l2_malloc(SAMPLE_COUNT * BUFF_SAMPLE_SIZE);
        if(buf_data == NULL){
            LOG_PRINT("ERROR: Allocating buffer FG Test Mic MEM_OUT");
            err =  PI_FAIL;
        }
        pi_sfu_buffer_init(&testerMic_out_buffers[bufidx], buf_data, SAMPLE_COUNT, BUFF_SAMPLE_SIZE);
    }

    // TDM MEM_OUT set callback
    for (uint32_t port = 0; port < PORT_MEMOUT_NUMBER; port++)
    {
        pi_evt_callback_irq_init(&tdm_mem_out_task[port], handle_mem_out_end, (void *)port);
        for (uint32_t i = 0; i < NB_BUFFERS; i++)
        {
            tdm_out_buffers[port][i].task = &tdm_mem_out_task[port];
        }
    }

    // FG Test Mic MEM_OUT set callback
    pi_evt_callback_irq_init(&testerMic_mem_out_task, testerMic_handle_mem_out_end, NULL);
    for (uint32_t i = 0; i < NB_BUFFERS; i++)
    {
        testerMic_out_buffers[i].task = &testerMic_mem_out_task;
    }

    // TDM MEM_IN buf init
    for (uint32_t port = 0; port < PORT_MEMIN_NUMBER; port++)
    {
        for (uint32_t bufidx = 0; bufidx < NB_BUFFERS; bufidx++)
        {
            void *buf_data = pi_l2_malloc(SAMPLE_COUNT * BUFF_SAMPLE_SIZE);
            if(buf_data == NULL){
                LOG_PRINT("ERROR: Allocating buffer TDM MEM_IN");
                err =  PI_FAIL;
            }
            pi_sfu_buffer_init(&tdm_in_buffers[port][bufidx], buf_data, SAMPLE_COUNT, BUFF_SAMPLE_SIZE);
        }
    }

    // FG Test Mic MEM_IN buf init
    for (uint32_t bufidx = 0; bufidx < NB_BUFFERS; bufidx++) // testerMic buffer 
    {
        void *buf_data = pi_l2_malloc(SAMPLE_COUNT * BUFF_SAMPLE_SIZE);
        if(buf_data == NULL){
            LOG_PRINT("ERROR: Allocating buffer FG Test Mic MEM_IN");
            err =  PI_FAIL;
        }
        pi_sfu_buffer_init(&testerMic_in_buffers[bufidx], buf_data, SAMPLE_COUNT, BUFF_SAMPLE_SIZE);
    }

    // TDM MEM_IN set callback
    for (uint32_t port = 0; port < PORT_MEMIN_NUMBER; port++)
    {
        pi_evt_callback_irq_init(&tdm_mem_in_task[port], handle_mem_in_end, (void *)port);
        for (uint32_t i = 0; i < NB_BUFFERS; i++)
        {
            tdm_in_buffers[port][i].task = &tdm_mem_in_task[port];
        }
    }

    // FG Test Mic MEM_IN set callback
    pi_evt_callback_irq_init(&testerMic_mem_in_task, testerMic_handle_mem_in_end, NULL); // testerMic buffer
    for (uint32_t i = 0; i < NB_BUFFERS; i++)
    {
        testerMic_in_buffers[i].task = &testerMic_mem_in_task;
    }

    retrieve_mem_ports();
    configureDenoiseMemInOut();

    return err;
}

void retrieve_mem_ports()
{
    #ifdef IS_LEFT_CUP
        tdm_memout_port[0] = pi_sfu_mem_port_get(tdm_graph, SFU_Name(AdcLeft, tdmMemOut));
        testerMic_memout_port = pi_sfu_mem_port_get(graph2.graph, SFU_Name(LeftMicTestG, micOut));
        testerMic_memin_port  = pi_sfu_mem_port_get(tdm_graph, SFU_Name(AdcLeft, TesterMicMemIn));
    #else
            tdm_memout_port[0] = pi_sfu_mem_port_get(tdm_graph, SFU_Name(AdcRight, tdmMemOut));
        
    #endif
        tdm_memin_port[0][0] = pi_sfu_mem_port_get(graph0.graph, SFU_Name(AncG, tdmMemIn));
        tdm_memin_port[1][0] = pi_sfu_mem_port_get(graph1.graph, SFU_Name(protectedTransparencyG, tdmMemIn));
}

void enqueue_mem_out_transfers(){
        /* Enqueue first uDMA transfers for MEM_OUT -> L2 */
    for (uint32_t port = 0; port < PORT_MEMOUT_NUMBER; port++)
    {
        for (uint32_t i = 0; i < NB_BUFFERS; i++)
        {
            pi_sfu_enqueue(tdm_graph, tdm_memout_port[port], &tdm_out_buffers[port][i]);
        }
    }
}

void enqueue_aanc_mem_out_transfers(){
    /* Enqueue first uDMA transfers for AANC MEM_OUT -> L2 */
    for (uint32_t i = 0; i < 2; i++)
    {
        pi_sfu_enqueue(getGraph(CUR_GRAPH), aancOuterMicOut.port, &aancOuterMicOut.buffers[i]);
    }
    for (uint32_t i = 0; i < 2; i++)
    {
        pi_sfu_enqueue(getGraph(CUR_GRAPH), aancInnerMicOut.port, &aancInnerMicOut.buffers[i]);
    }
}

// leftTesterMic
void enqueue_leftTesterMic_out_transfers(){
    /* Enqueue first uDMA transfers for MEM_OUT -> L2 */
    for (uint32_t i = 0; i < NB_BUFFERS; i++)
    {
        pi_sfu_enqueue(curGraph->graph, testerMic_memout_port, &testerMic_out_buffers[i]);
    }
}

void enqueue_mem_in_transfers(){
        /* Enqueue first uDMA transfers for L2 - MEMIN */
    for (uint32_t port = 0; port < PORT_MEMIN_NUMBER; port++)
    {
        for (uint32_t i = 0; i < NB_BUFFERS; i++)
        {
            
            pi_sfu_enqueue(curGraph->graph, tdm_memin_port[curGraph->graphNum][port], &tdm_in_buffers[port][i]);
            // LOG_PRINT("%u", i);
        }
    }
}

void enqueue_leftTesterMic_in_transfers(){
    /* Enqueue first uDMA transfers for L2 - MEMIN */
    for (uint32_t i = 0; i < NB_BUFFERS; i++)
    {
        pi_sfu_enqueue(tdm_graph, testerMic_memin_port, &testerMic_in_buffers[i]);
    }
}

void denoise_enqueue_mem_out_transfers(){
    for (int i = 0; i < NB_BUFF_IN; i++)
    {
        if (getIsBoomMicRoutedThroughTDM())
        {
            pi_sfu_enqueue(tdm_graph, denoise_memout_port, &skip_denoise_pdmin_buff[i]);
        }
        else
        {
            pi_sfu_enqueue(tdm_graph, denoise_memout_port, &denoise_pdmin_buff[i]);
        }
    }
}

void denoise_enqueue_mem_in_transfers(){
    for (int i = 0; i < NB_BUFF_OUT; i++) {
        if (getIsBoomMicRoutedThroughTDM())
        {  
            pi_sfu_enqueue(tdm_graph, denoise_memin_port, &skip_denoise_pdmout_buff[i]);
        }
        else
        {
            pi_sfu_enqueue(tdm_graph, denoise_memin_port, &denoise_pdmout_buff[i]);
        }
    }
}

void denoise_mem_in_end(void *arg)
{
    if (getIsBoomMicRoutedThroughTDM())
    {
        pi_sfu_enqueue(
            tdm_graph,
            denoise_memin_port,
            &skip_denoise_pdmout_buff[denoise_pdmout_buff_idx]);
    }
    else
    {
        pi_sfu_enqueue(
            tdm_graph,
            denoise_memin_port,
            &denoise_pdmout_buff[denoise_pdmout_buff_idx]);
    }
    denoise_pdmout_buff_idx = !denoise_pdmout_buff_idx;
}

void denoise_mem_out_end(void *arg)
{

    if (getIsBoomMicRoutedThroughTDM())
    {
        // int32_t val1 =  ((int32_t*)skip_denoise_pdmin_buff[0].data)[0];
        // if (val1 > 999999999 || val1 < -999999999)
        // {
        //     ((int32_t*)skip_denoise_pdmin_buff[denoise_pdmin_buff_idx].data)[0] = 0;
        // }
        // Enqueue next buffer
        pi_sfu_enqueue(
            tdm_graph,
            denoise_memout_port,
            &skip_denoise_pdmin_buff[denoise_pdmin_buff_idx]);
        denoise_pdmin_buff_idx = !denoise_pdmin_buff_idx;

        memcpy(skip_denoise_pdmout_buff[!denoise_pdmout_buff_idx].data, skip_denoise_pdmin_buff[!denoise_pdmin_buff_idx].data, sizeof(float) * 1);
    }
    else
    {
        // int32_t val2 =  ((int32_t*)skip_denoise_pdmin_buff[0].data)[0];
        // if (val2 > 999999999 || val2 < -999999999)
        // {
        //     ((int32_t*)denoise_pdmin_buff[denoise_pdmin_buff_idx].data)[0] = 0;
        // }
        // Enqueue next buffer
        pi_sfu_enqueue(
            tdm_graph,
            denoise_memout_port,
            &denoise_pdmin_buff[denoise_pdmin_buff_idx]);
        denoise_pdmin_buff_idx = !denoise_pdmin_buff_idx;

        //memcpy(denoise_pdmout_buff[denoise_pdmout_buff_idx].data, denoise_pdmin_buff[denoise_pdmin_buff_idx].data, sizeof(int) * FRAME_STEP);
    }
    pi_evt_push(&proc_task_pdmin);
}

void configureDenoiseMemInOut()
{
    #ifdef IS_LEFT_CUP
    // Allocated Output buffers
    // denoise_memin_port = pi_sfu_mem_port_get(tdm_graph, SFU_Name(AdcLeft, BoomClear));
    if (denoise_memin_port == NULL)
    {
        LOG_PRINT("Failed to get MEM_OUT port references\n");
    }
    pi_evt_callback_irq_init(&denoise_mem_in_task, denoise_mem_in_end, 0);

    for (int i = 0; i < NB_BUFF_OUT; i++)
    {
        void *data = pi_l2_malloc(CHUNK_SIZE);
        if (data == NULL)
        {
            LOG_PRINT("error allocating buffer out\n");
        }
        if(getIsBoomMicRoutedThroughTDM() == 0){
            for (int p = 0; p < FRAME_STEP; p++)
                ((int *)data)[p] = 0;
            pi_sfu_buffer_init(&denoise_pdmout_buff[i], data, FRAME_STEP, sizeof(float));
        }
        else{
            for (int p = 0; p < 1; p++)
                ((int *)data)[p] = 0;
            pi_sfu_buffer_init(&skip_denoise_pdmout_buff[i], data, 1, sizeof(float));
        }

        skip_denoise_pdmout_buff[i].task = &denoise_mem_in_task;
        denoise_pdmout_buff[i].task = &denoise_mem_in_task;
    }
    #endif

    // Allocate Input buffers
    #ifdef IS_LEFT_CUP
    // denoise_memout_port = pi_sfu_mem_port_get(tdm_graph, SFU_Name(AdcLeft, BoomNoisy));
    #else
    denoise_memout_port = pi_sfu_mem_port_get(tdm_graph, SFU_Name(AdcRight, BoomWake));
    #endif
    if (denoise_memout_port == NULL)
    {
        LOG_PRINT("Failed to get MEM_IN port references\n");
    }
    pi_evt_callback_irq_init(&denoise_mem_out_task, denoise_mem_out_end, 0);

    for (int i = 0; i < NB_BUFF_IN; i++)
    {
        void *data = pi_l2_malloc(CHUNK_SIZE);
        if (data == NULL)
        {
            LOG_PRINT("error allocating buffer in\n");
        }

        if(getIsBoomMicRoutedThroughTDM() == 0){
            for (int p = 0; p < FRAME_STEP; p++)
                ((int *)data)[p] = 0;
            pi_sfu_buffer_init(&denoise_pdmin_buff[i], data, FRAME_STEP, sizeof(float));
            denoise_pdmin_buff[i].task = &denoise_mem_out_task;
        }

        else{
            for (int p = 0; p < 1; p++)
                ((int *)data)[p] = 0;
            pi_sfu_buffer_init(&skip_denoise_pdmin_buff[i], data, 1, sizeof(float));
            skip_denoise_pdmin_buff[i].task = &denoise_mem_out_task;
        }
    }

    LOG_PRINT("Buffers MEM_OUT/MEM_IN for uDMA transfer initialized\n");
}

pi_err_t graphBindMicTest(pi_sfu_graph_t* bindingGraph1, pi_sfu_graph_t* bindingGraph2, pi_sfu_graph_t* bindingGraph3, pi_sfu_graph_t* tdmGraph, pi_device_t *i2sDevice2, int microphoneTest, TdmGraphCase tdmGraphCase)
{
    pi_err_t err = PI_OK;    
    ancGBind(bindingGraph1, SFU_Name(AncG, outerFrontMicIn1), SFU_Name(AncG, outerRearMicIn1), SFU_Name(AncG, innerMicIn1), SFU_Name(AncG, pdmOut1));
    protectedTransparencyGraphBind(bindingGraph2, SFU_Name(protectedTransparencyG, outerFrontMicIn1), SFU_Name(protectedTransparencyG, outerRearMicIn1), SFU_Name(protectedTransparencyG, innerMicIn1), SFU_Name(protectedTransparencyG, pdmOut1));
    #ifdef IS_LEFT_CUP
        adcLGraphBind(tdmGraph, i2sDevice2, SFU_Name(AdcLeft, extRadio), SFU_Name(AdcLeft, radio), SFU_Name(AdcLeft, boomMic), SFU_Name(AdcLeft, bluetooth), SFU_Name(AdcLeft, boomTdmOut), SFU_Name(AdcLeft, btTdmOut), tdmGraphCase);
        microphoneTestGraphBind(bindingGraph3, SFU_Name(LeftMicTestG, microphoneUnderTest), SFU_Name(RightMicTestG, pdmOut), microphoneTest); // pdm out is only here as a placeholder
    #else
        adcRGraphBind(tdmGraph, i2sDevice2, SFU_Name(AdcRight, extRadio), SFU_Name(AdcRight, radio), SFU_Name(AdcRight, boomMic), SFU_Name(AdcRight, bluetooth), SFU_Name(AdcRight, extRadioTdmOut), SFU_Name(AdcRight, radioTdmOut), tdmGraphCase);
        microphoneTestGraphBind(bindingGraph3, SFU_Name(RightMicTestG, microphoneUnderTest), SFU_Name(RightMicTestG, pdmOut), microphoneTest);
    #endif
    return err;
}

pi_err_t graphBind(pi_sfu_graph_t* bindingGraph1, pi_sfu_graph_t* bindingGraph2, pi_sfu_graph_t* tdmGraph, pi_device_t *i2sDevice2)
{
    pi_err_t err = PI_OK;    
        ancGBind(bindingGraph1, SFU_Name(AncG, outerFrontMicIn1), SFU_Name(AncG, outerRearMicIn1), SFU_Name(AncG, innerMicIn1), SFU_Name(AncG, pdmOut1));
        protectedTransparencyGraphBind(bindingGraph2, SFU_Name(protectedTransparencyG, outerFrontMicIn1), SFU_Name(protectedTransparencyG, outerRearMicIn1), SFU_Name(protectedTransparencyG, innerMicIn1), SFU_Name(protectedTransparencyG, pdmOut1));
    #ifdef IS_LEFT_CUP
        adcLGraphBind(tdmGraph, i2sDevice2, SFU_Name(AdcLeft, extRadio), SFU_Name(AdcLeft, radio), SFU_Name(AdcLeft, boomMic), SFU_Name(AdcLeft, bluetooth), SFU_Name(AdcLeft, boomTdmOut), SFU_Name(AdcLeft, btTdmOut), NormalTdmOperation);
    #else
        adcRGraphBind(tdmGraph, i2sDevice2, SFU_Name(AdcRight, extRadio), SFU_Name(AdcRight, radio), SFU_Name(AdcRight, boomMic), SFU_Name(AdcRight, bluetooth), SFU_Name(AdcRight, extRadioTdmOut), SFU_Name(AdcRight, radioTdmOut), NormalTdmOperation);
    #endif
    return err;
}

pi_err_t ancGBind(pi_sfu_graph_t* bindingGraph, int32_t fff, int32_t bff, int32_t fb, int32_t dac)
{
    pi_err_t err = PI_OK;

    // Microphone Selection
    pi_sfu_pdm_itf_id_t pdm_in_itf_front_ff_mic = { FF_SAI_PORT, FFF_SAI_CHANNEL, 0};
    pi_sfu_pdm_itf_id_t pdm_in_itf_back_ff_mic = { FF_SAI_PORT, BFF_SAI_CHANNEL, 0};
    pi_sfu_pdm_itf_id_t pdm_in_itf_fb_mic = { FB_SAI_PORT, FB_SAI_CHANNEL, 0};

    if (PI_OK != pi_sfu_graph_pdm_bind(bindingGraph, fff,  &pdm_in_itf_front_ff_mic))    {        err = PI_FAIL;        LOG_PRINT("ancGraphBind, Failed to open mic_tf_measurement\n");    } 
    if (PI_OK != pi_sfu_graph_pdm_bind(bindingGraph, bff,  &pdm_in_itf_back_ff_mic))    {        err = PI_FAIL;        LOG_PRINT("ancGraphBind, Failed to open mic_tf_measurement\n");    } 
    if (PI_OK != pi_sfu_graph_pdm_bind(bindingGraph, fb,  &pdm_in_itf_fb_mic))    {        err = PI_FAIL;        LOG_PRINT("ancGraphBind, Failed to open mic_tf_measurement\n");    } 
    

    // Speaker setup:
    pi_sfu_pdm_itf_id_t pdm_out_itf_id = {SPEAKER_PORT, DAC_OUTPUT_SAI_PORT_CHANNEL_ID, DAC_OUTPUT_SAI_PORT_IS_OUTPUT};
    if (PI_OK != pi_sfu_graph_pdm_bind(bindingGraph, dac,  &pdm_out_itf_id))    {        err = PI_FAIL;        LOG_PRINT("ancGraphBind, Failed to open pdmOut\n");    }

    return err;
}

pi_err_t tranGBind(pi_sfu_graph_t* bindingGraph, int32_t fff, int32_t bff, int32_t dac)
{
    pi_err_t err = PI_OK;

    // Microphone Selection
    #ifdef IS_LEFT_CUP
    pi_sfu_pdm_itf_id_t pdm_in_itf_front_ff_mic = { FF_SAI_PORT, BFF_SAI_CHANNEL, 0};
    pi_sfu_pdm_itf_id_t pdm_in_itf_back_ff_mic = { FF_SAI_PORT, FFF_SAI_CHANNEL, 0};
    #else
    pi_sfu_pdm_itf_id_t pdm_in_itf_front_ff_mic = { FF_SAI_PORT, FFF_SAI_CHANNEL, 0};
    pi_sfu_pdm_itf_id_t pdm_in_itf_back_ff_mic = { FF_SAI_PORT, BFF_SAI_CHANNEL, 0};
    #endif

    if (PI_OK != pi_sfu_graph_pdm_bind(bindingGraph, fff,  &pdm_in_itf_front_ff_mic))    {        err = PI_FAIL;        LOG_PRINT("ancGraphBind, Failed to open mic_tf_measurement\n");    } 

    if (PI_OK != pi_sfu_graph_pdm_bind(bindingGraph, bff,  &pdm_in_itf_back_ff_mic))    {        err = PI_FAIL;        LOG_PRINT("ancGraphBind, Failed to open mic_tf_measurement\n");    }    

    // Speaker setup:
    pi_sfu_pdm_itf_id_t pdm_out_itf_id = {DAC_OUTPUT_SAI_PORT, DAC_OUTPUT_SAI_PORT_CHANNEL_ID, DAC_OUTPUT_SAI_PORT_IS_OUTPUT};
    if (PI_OK != pi_sfu_graph_pdm_bind(bindingGraph, dac,  &pdm_out_itf_id))    {        err = PI_FAIL;        LOG_PRINT("ancGraphBind, Failed to open pdmOut\n");    }

    return err;
}

pi_err_t adcLGraphBind(pi_sfu_graph_t* bindingGraph, pi_device_t *i2sDevice2, int32_t extRadioIn, int32_t radioIn, int32_t boomMicIn, int32_t bluetoothIn, int32_t boomMicOut, int32_t bluetoothOut, TdmGraphCase tdmGraphCase)
{
    pi_err_t err = PI_OK;

    // Microphone Selection
    pi_sfu_i2s_itf_id_t sfu_i2s;
    sfu_i2s.is_output = 0;
    sfu_i2s.sai = 2;
    err =  pi_sfu_graph_i2s_bind(tdm_graph, extRadioIn,   &sfu_i2s, &input_stream_id[1]); // this is actually the boom mic
    err =  pi_sfu_graph_i2s_bind(tdm_graph, radioIn,   &sfu_i2s, &input_stream_id[2]);
    err =  pi_sfu_graph_i2s_bind(tdm_graph, boomMicIn,   &sfu_i2s, &input_stream_id[3]);
    err =  pi_sfu_graph_i2s_bind(tdm_graph, bluetoothIn, &sfu_i2s, &input_stream_id[4]);

    if(err) { LOG_PRINT("Failed to bind input I2S to SFU\n"); return err; }
    
    pi_i2s_channel_conf_t tlv320_i2s_channel_conf; // SAI channel configuration
    for(uint8_t channel = 1; channel < 5; channel++)
    {
        pi_i2s_channel_conf_init(&tlv320_i2s_channel_conf);
        tlv320_i2s_channel_conf.options =   PI_I2S_OPT_IS_RX    |
                                            PI_I2S_OPT_ENABLED;
        tlv320_i2s_channel_conf.format  =   PI_I2S_CH_FMT_DATA_ORDER_MSB    |
                                            PI_I2S_CH_FMT_DATA_ALIGN_RIGHT  |
                                            PI_I2S_CH_FMT_DATA_SIGN_EXTEND;
        tlv320_i2s_channel_conf.word_size = TDM_WORD_SIZE;
        tlv320_i2s_channel_conf.stream_id = input_stream_id[channel];

        err = pi_i2s_channel_conf_set(i2sDevice2, channel, &tlv320_i2s_channel_conf);
        if(err) { LOG_PRINT("Failed to set TLV320's I2S channel conf\n"); return err; }
    }

    pi_sfu_i2s_itf_id_t out_i2s;
    out_i2s.is_output = 1;
    out_i2s.sai = 2;
    err =  pi_sfu_graph_i2s_bind(tdm_graph, boomMicOut, &out_i2s, &output_stream_id[3]);
    err =  pi_sfu_graph_i2s_bind(tdm_graph, bluetoothOut, &out_i2s, &output_stream_id[4]);

    pi_i2s_channel_conf_t DO_i2s_channel_conf; // SAI channel configuration
    for(uint8_t channel = 3; channel < 5; channel++)
    {
        pi_i2s_channel_conf_init(&DO_i2s_channel_conf);
        DO_i2s_channel_conf.options =   PI_I2S_OPT_IS_TX    |
                                            PI_I2S_OPT_ENABLED;
        DO_i2s_channel_conf.format  =   PI_I2S_CH_FMT_DATA_ORDER_MSB    |
                                            PI_I2S_CH_FMT_DATA_ALIGN_RIGHT  |
                                            PI_I2S_CH_FMT_DATA_SIGN_EXTEND;
        DO_i2s_channel_conf.word_size = TDM_WORD_SIZE;
        DO_i2s_channel_conf.stream_id = output_stream_id[channel];

        err = pi_i2s_channel_conf_set(i2sDevice2, channel, &DO_i2s_channel_conf);
        if(err) { LOG_PRINT("Failed to set TLV320's I2S channel conf\n"); return err; }
    }

    // Speaker setup:
    pi_sfu_pdm_itf_id_t pdm_out_itf_id2 = {0, DAC_OUTPUT_SAI_PORT_CHANNEL_ID, DAC_OUTPUT_SAI_PORT_IS_OUTPUT};
    if (tdmGraphCase == NormalTdmOperation)
    {
        // printf("normal tdm\n");
        pi_sfu_volume_set(BOOM_MIC_VOL_ID, 1000000, -20);
        pi_sfu_volume_set(AUDIO_CABLE_VOL_ID, 0, -20);

        pi_sfu_pdm_itf_id_t pdm_out_itf_id2 = {AUDIO_CABLE_PORT, 0, DAC_OUTPUT_SAI_PORT_IS_OUTPUT};
        if (PI_OK != pi_sfu_graph_pdm_bind(bindingGraph, SFU_Name(AdcLeft, boomMicOutput),  &pdm_out_itf_id2))    {        err = PI_FAIL;        LOG_PRINT("ancGraphBind, Failed to open dacOut\n");    }

    }
    else if (tdmGraphCase == RouteExternalAudio || tdmGraphCase == Pinna)
    {
        LOG_PRINT("route external\n");
        pi_sfu_volume_set(BOOM_MIC_VOL_ID, 0, -20);
        pi_sfu_volume_set(AUDIO_CABLE_VOL_ID, 1000000, -20);
        pi_sfu_volume_set(TDM_BOOM_VOL_ID, 0, -20);

        pi_sfu_pdm_itf_id_t pdm_out_itf_id2 = {SPEAKER_PORT, 0, DAC_OUTPUT_SAI_PORT_IS_OUTPUT};
        if (PI_OK != pi_sfu_graph_pdm_bind(bindingGraph, SFU_Name(AdcLeft, boomMicOutput),  &pdm_out_itf_id2))    {        err = PI_FAIL;        LOG_PRINT("ancGraphBind, Failed to open dacOut\n");    }
    }
    else if (tdmGraphCase == MuteExternalAudio)
    {
        LOG_PRINT("route internal\n");
        pi_sfu_volume_set(BOOM_MIC_VOL_ID, 0, -20);
        pi_sfu_volume_set(AUDIO_CABLE_VOL_ID, 0, -20);
        pi_sfu_volume_set(TDM_BOOM_VOL_ID, 0, -20);

        pi_sfu_pdm_itf_id_t pdm_out_itf_id2 = {SPEAKER_PORT, 0, DAC_OUTPUT_SAI_PORT_IS_OUTPUT};
        if (PI_OK != pi_sfu_graph_pdm_bind(bindingGraph, SFU_Name(AdcLeft, boomMicOutput),  &pdm_out_itf_id2))    {        err = PI_FAIL;        LOG_PRINT("ancGraphBind, Failed to open dacOut\n");    }
    }
    return err;
}

pi_err_t adcRGraphBind(pi_sfu_graph_t* bindingGraph, pi_device_t *i2sDevice2, int32_t extRadioIn, int32_t radioIn, int32_t boomMicIn, int32_t bluetoothIn, int32_t extRadioOut, int32_t radioOut, TdmGraphCase tdmGraphCase)
{
    pi_err_t err = PI_OK;

    // Microphone Selection
    pi_sfu_i2s_itf_id_t sfu_i2s;
    sfu_i2s.is_output = 0;
    sfu_i2s.sai = 2;

    #if defined(IS_4_2_BOARD) || defined(IS_4_3_BOARD) || defined(IS_4_5_BOARD)
        err =  pi_sfu_graph_i2s_bind(tdm_graph, extRadioIn,   &sfu_i2s, &input_stream_id[1]); // this is actually the boom mic
        err =  pi_sfu_graph_i2s_bind(tdm_graph, radioIn,   &sfu_i2s, &input_stream_id[2]); // this is actually the boom mic
        err =  pi_sfu_graph_i2s_bind(tdm_graph, boomMicIn,   &sfu_i2s, &input_stream_id[3]); // this is actually the boom mic
        err =  pi_sfu_graph_i2s_bind(tdm_graph, bluetoothIn, &sfu_i2s, &input_stream_id[4]);

        if(err) { LOG_PRINT("Failed to bind input I2S to SFU\n"); return err; }
    
        pi_i2s_channel_conf_t tlv320_i2s_channel_conf; // SAI channel configuration
        for(uint8_t channel = 1; channel < 5; channel++)
        {
            pi_i2s_channel_conf_init(&tlv320_i2s_channel_conf);
            tlv320_i2s_channel_conf.options =   PI_I2S_OPT_IS_RX    |
                                                PI_I2S_OPT_ENABLED;
            tlv320_i2s_channel_conf.format  =   PI_I2S_CH_FMT_DATA_ORDER_MSB    |
                                                PI_I2S_CH_FMT_DATA_ALIGN_RIGHT  |
                                                PI_I2S_CH_FMT_DATA_SIGN_EXTEND;
            tlv320_i2s_channel_conf.word_size = TDM_WORD_SIZE;
            tlv320_i2s_channel_conf.stream_id = input_stream_id[channel];

            err = pi_i2s_channel_conf_set(i2sDevice2, channel, &tlv320_i2s_channel_conf);
            if(err) { LOG_PRINT("Failed to set TLV320's I2S channel conf\n"); return err; }
        }


        if (tdmGraphCase == NormalTdmOperation)
        {
            pi_sfu_volume_set(BOOM_MIC_VOL_ID, 1000000, -20);
            pi_sfu_volume_set(AUDIO_CABLE_VOL_ID, 0, -20);

            pi_sfu_pdm_itf_id_t pdm_out_itf_id2 = {AUDIO_CABLE_PORT, 0, DAC_OUTPUT_SAI_PORT_IS_OUTPUT};
            if (PI_OK != pi_sfu_graph_pdm_bind(bindingGraph, SFU_Name(AdcRight, boomMicOutput),  &pdm_out_itf_id2))    {        err = PI_FAIL;        LOG_PRINT("ancGraphBind, Failed to open dacOut\n");    }

        }
        else if (tdmGraphCase == RouteBoomMic)
        {
            pi_sfu_volume_set(BOOM_MIC_VOL_ID, 1000000, -20);
            pi_sfu_volume_set(AUDIO_CABLE_VOL_ID, 0, -20);

            pi_sfu_pdm_itf_id_t pdm_out_itf_id2 = {AUDIO_CABLE_PORT, 0, DAC_OUTPUT_SAI_PORT_IS_OUTPUT};
            if (PI_OK != pi_sfu_graph_pdm_bind(bindingGraph, SFU_Name(AdcRight, boomMicOutput),  &pdm_out_itf_id2))    {        err = PI_FAIL;        LOG_PRINT("ancGraphBind, Failed to open dacOut\n");    }

        }
        else if (tdmGraphCase == RouteExternalAudio || tdmGraphCase == Pinna)
        {
            pi_sfu_volume_set(BOOM_MIC_VOL_ID, 0, -20);
            pi_sfu_volume_set(AUDIO_CABLE_VOL_ID, 1000000, -20);

            pi_sfu_pdm_itf_id_t pdm_out_itf_id2 = {SPEAKER_PORT, 0, DAC_OUTPUT_SAI_PORT_IS_OUTPUT};
            if (PI_OK != pi_sfu_graph_pdm_bind(bindingGraph, SFU_Name(AdcRight, boomMicOutput),  &pdm_out_itf_id2))    {        err = PI_FAIL;        LOG_PRINT("ancGraphBind, Failed to open dacOut\n");    }
        }
        else if (tdmGraphCase == MuteExternalAudio)
        {
            pi_sfu_volume_set(BOOM_MIC_VOL_ID, 0, -20);
            pi_sfu_volume_set(AUDIO_CABLE_VOL_ID, 0, -20);
            pi_sfu_pdm_itf_id_t pdm_out_itf_id2 = {SPEAKER_PORT, 0, DAC_OUTPUT_SAI_PORT_IS_OUTPUT};
            if (PI_OK != pi_sfu_graph_pdm_bind(bindingGraph, SFU_Name(AdcRight, boomMicOutput),  &pdm_out_itf_id2))    {        err = PI_FAIL;        LOG_PRINT("ancGraphBind, Failed to open dacOut\n");    }
        }
        else 
        {
            pi_sfu_volume_set(BOOM_MIC_VOL_ID, 1000000, -20);
            pi_sfu_volume_set(AUDIO_CABLE_VOL_ID, 0, -20);

            pi_sfu_pdm_itf_id_t pdm_out_itf_id2 = {AUDIO_CABLE_PORT, 0, DAC_OUTPUT_SAI_PORT_IS_OUTPUT};
            if (PI_OK != pi_sfu_graph_pdm_bind(bindingGraph, SFU_Name(AdcRight, boomMicOutput),  &pdm_out_itf_id2))    {        err = PI_FAIL;        LOG_PRINT("ancGraphBind, Failed to open dacOut\n");    }
        }

        pi_sfu_i2s_itf_id_t out_i2s;
        out_i2s.is_output = 1;
        out_i2s.sai = 2;
        err =  pi_sfu_graph_i2s_bind(tdm_graph, extRadioOut, &out_i2s, &output_stream_id[1]);
        err =  pi_sfu_graph_i2s_bind(tdm_graph, radioOut, &out_i2s, &output_stream_id[2]);

        pi_i2s_channel_conf_t DO_i2s_channel_conf; // SAI channel configuration
        for(uint8_t channel = 1; channel < 3; channel++)
        {
            pi_i2s_channel_conf_init(&DO_i2s_channel_conf);
            DO_i2s_channel_conf.options =   PI_I2S_OPT_IS_TX    |
                                                PI_I2S_OPT_ENABLED;
            DO_i2s_channel_conf.format  =   PI_I2S_CH_FMT_DATA_ORDER_MSB    |
                                                PI_I2S_CH_FMT_DATA_ALIGN_RIGHT  |
                                                PI_I2S_CH_FMT_DATA_SIGN_EXTEND;
            DO_i2s_channel_conf.word_size = TDM_WORD_SIZE;
            DO_i2s_channel_conf.stream_id = output_stream_id[channel];

            err = pi_i2s_channel_conf_set(i2sDevice2, channel, &DO_i2s_channel_conf);
            if(err) { LOG_PRINT("Failed to set TLV320's I2S channel conf\n"); return err; }
        }
    #else
        // err =  pi_sfu_graph_i2s_bind(tdm_graph, boomMicIn,   &sfu_i2s, &input_stream_id[3]);
        err =  pi_sfu_graph_i2s_bind(tdm_graph, bluetoothIn, &sfu_i2s, &input_stream_id[4]);

        if(err) { LOG_PRINT("Failed to bind input I2S to SFU\n"); return err; }
    
        pi_i2s_channel_conf_t tlv320_i2s_channel_conf; // SAI channel configuration
        for(uint8_t channel = 4; channel < 5; channel++)
        {
            pi_i2s_channel_conf_init(&tlv320_i2s_channel_conf);
            tlv320_i2s_channel_conf.options =   PI_I2S_OPT_IS_RX    |
                                                PI_I2S_OPT_ENABLED;
            tlv320_i2s_channel_conf.format  =   PI_I2S_CH_FMT_DATA_ORDER_MSB    |
                                                PI_I2S_CH_FMT_DATA_ALIGN_RIGHT  |
                                                PI_I2S_CH_FMT_DATA_SIGN_EXTEND;
            tlv320_i2s_channel_conf.word_size = TDM_WORD_SIZE;
            tlv320_i2s_channel_conf.stream_id = input_stream_id[channel];

            err = pi_i2s_channel_conf_set(i2sDevice2, channel, &tlv320_i2s_channel_conf);
            if(err) { LOG_PRINT("Failed to set TLV320's I2S channel conf\n"); return err; }
        }
    #endif

    return err;
}

pi_err_t protectedTransparencyGraphBind(pi_sfu_graph_t* bindingGraph, int32_t frontMic, int32_t rearMic, int32_t feedbackMic, int32_t dac)
{
    pi_err_t err = PI_OK;

    // Microphone Selection
    pi_sfu_pdm_itf_id_t pdm_in_itf_id_left_mic  = { FF_SAI_PORT, FFF_SAI_CHANNEL,  0};
    pi_sfu_pdm_itf_id_t pdm_in_itf_id_right_mic = { FF_SAI_PORT, BFF_SAI_CHANNEL, 0};
    pi_sfu_pdm_itf_id_t pdm_in_itf_sdo_id_left_mic = { FB_SAI_PORT, FB_SAI_CHANNEL, 0};

    if (PI_OK != pi_sfu_graph_pdm_bind(bindingGraph, frontMic,  &pdm_in_itf_id_left_mic))
    {
        err = PI_FAIL;
        LOG_PRINT("protectedTransparencyGraphBind, Failed to open micFront\n");
    }       

    if (PI_OK != pi_sfu_graph_pdm_bind(bindingGraph, rearMic,  &pdm_in_itf_id_right_mic))
    {
        err = PI_FAIL;
        LOG_PRINT("protectedTransparencyGraphBind, Failed to open micRear\n");
    } 

    if (PI_OK != pi_sfu_graph_pdm_bind(bindingGraph, feedbackMic,  &pdm_in_itf_sdo_id_left_mic))
    {
        err = PI_FAIL;
        LOG_PRINT("ancGraphBind, Failed to open micFeedback\n");
    }

    // Speaker setup:
    pi_sfu_pdm_itf_id_t pdm_out_itf_id = {DAC_OUTPUT_SAI_PORT, DAC_OUTPUT_SAI_PORT_CHANNEL_ID, DAC_OUTPUT_SAI_PORT_IS_OUTPUT};
    if (PI_OK != pi_sfu_graph_pdm_bind(bindingGraph, dac,  &pdm_out_itf_id))
    {
        err = PI_FAIL;
        LOG_PRINT("protectedTransparencyGraphBind, Failed to open pdmOut\n");
    }

    return err;
}

pi_err_t microphoneTestGraphBind(pi_sfu_graph_t* bindingGraph, int32_t microphoneUnderTest, int32_t dac, uint8_t whichMicrophone)
{
    pi_err_t err = PI_OK;

    // Microphone Selection
    if (whichMicrophone == 0)
    {
        pi_sfu_pdm_itf_id_t pdm_in_itf_front_ff_mic = { FB_SAI_PORT, FB_SAI_CHANNEL, 0};
        if (PI_OK != pi_sfu_graph_pdm_bind(bindingGraph, microphoneUnderTest,  &pdm_in_itf_front_ff_mic))    {        err = PI_FAIL;        LOG_PRINT("RightMicTestG, Failed to open microphoneUnderTest\n");    } 
    }
    else if (whichMicrophone == 1)
    {
        pi_sfu_pdm_itf_id_t pdm_in_itf_front_ff_mic = { FF_SAI_PORT, FFF_SAI_CHANNEL,  0};
        if (PI_OK != pi_sfu_graph_pdm_bind(bindingGraph, microphoneUnderTest,  &pdm_in_itf_front_ff_mic))    {        err = PI_FAIL;        LOG_PRINT("RightMicTestG, Failed to open microphoneUnderTest\n");    } 
    }
    else if (whichMicrophone == 2)
    {
        pi_sfu_pdm_itf_id_t pdm_in_itf_front_ff_mic = { FF_SAI_PORT, BFF_SAI_CHANNEL, 0};
        if (PI_OK != pi_sfu_graph_pdm_bind(bindingGraph, microphoneUnderTest,  &pdm_in_itf_front_ff_mic))    {        err = PI_FAIL;        LOG_PRINT("RightMicTestG, Failed to open microphoneUnderTest\n");    } 
    }

    #ifndef IS_LEFT_CUP
    // Speaker setup:
    pi_sfu_pdm_itf_id_t pdm_out_itf_id = {AUDIO_CABLE_PORT, DAC_OUTPUT_SAI_PORT_CHANNEL_ID, DAC_OUTPUT_SAI_PORT_IS_OUTPUT};
    if (PI_OK != pi_sfu_graph_pdm_bind(bindingGraph, dac,  &pdm_out_itf_id))    {        err = PI_FAIL;        LOG_PRINT("RightMicTestG, Failed to open pdmOut\n");    }
    #endif

    return err;
}

static void handle_out_transfer_end(void *arg)
{
    // Preparing anc_memout_port for next buffer from sfu uDMA output channel
    pi_sfu_enqueue(curGraph, anc_memout_port, &anc_out_buffers[anc_out_buffer_idx]);

    int out_idx = anc_out_buffer_idx;
    int32_t in[1] = {*(int32_t *)anc_out_buffers[out_idx].data};                                                                         

    // Ingests FB mic data and then adjusts FB channel gain adaptively during runtime. No return audio data sent to SFU
    anc_fc_process_sample(in);

    anc_out_buffer_idx ^= 1;
}

pi_err_t prepSFUForGraphSwitch(pi_sfu_graph_t* modeGraph, pi_sfu_graph_t* tdmGraph)
{
    pi_err_t err = PI_OK;
    pi_sfu_volume_set(SYSTEM_VOL_ID, getAudioTaperValue(0), -20);

    err += I2STransmissionHandler(PI_I2S_IOCTL_STOP);
    pi_sfu_graph_unload(modeGraph);
    pi_sfu_graph_unload(tdmGraph);

    // Both graphs use pdm out, need to power down / power up the sfu to avoid corrupted pdm values
    pi_sfu_switch(0,1); // Power down
    pi_sfu_switch(1,1); // Power up

    pi_sfu_volume_set(SYSTEM_VOL_ID, getAudioTaperValue(0), -20);

    return err;
}

pi_err_t SFUStartNewGraph(pi_sfu_graph_t* modeGraph, pi_sfu_graph_t* tdmGraph)
{
    //! To Do: Determine why graph re-binding needs to take place here... (related to resetting audio clocks?)
    graphBind(getGraph(ANC_GRAPH), getGraph(TRANSPARENCY_GRAPH), getGraph(TDM_GRAPH), getI2sDevice(SAI2));
    pi_sfu_audio_clock_set(CLK_AUD0, 1, 48000);
    enqueue_mem_out_transfers();
    enqueue_mem_in_transfers();
    enqueue_aanc_mem_out_transfers();
    
    pi_sfu_graph_load(tdmGraph);
    #ifdef IS_LEFT_CUP
    pi_time_wait_us(500);
    #else
    pi_time_wait_us(50000);
    #endif
    
    pi_sfu_audio_clock_set(CLK_AUD1, 1, 12000);
    denoise_enqueue_mem_out_transfers();
    denoise_enqueue_mem_in_transfers();
    if (curGraph != NULL && curGraph->graphNum == TRANSPARENCY_GRAPH)
    {
        enqueue_limiter_mem_out_transfers(limiterMemOutPort[0], curGraph, limiterMemOutSfuFcBuffers[0]);
        enqueue_limiter_mem_in_transfers(limiterMemInPort[0], curGraph, limiterMemInFcSfuBuffers[0]);
    }
    pi_sfu_graph_load(modeGraph);
    
    return I2STransmissionHandler(PI_I2S_IOCTL_START);
}

pi_err_t SFUStartNewGraphMicTest(pi_sfu_graph_t* modeGraph, pi_sfu_graph_t* tdmGraph, int microphoneTest, TdmGraphCase tdmGraphCase)
{
    //! To Do: Determine why graph re-binding needs to take place here... (related to resetting audio clocks?)
    graphBindMicTest(getGraph(ANC_GRAPH), getGraph(TRANSPARENCY_GRAPH), getGraph(MIC_TEST_GRAPH), getGraph(TDM_GRAPH), getI2sDevice(SAI2), microphoneTest, tdmGraphCase);
    pi_sfu_audio_clock_set(CLK_AUD0, 1, 48000);
    enqueue_mem_out_transfers();
    enqueue_mem_in_transfers();
    #ifdef IS_LEFT_CUP
    enqueue_leftTesterMic_out_transfers();
    enqueue_leftTesterMic_in_transfers();
    #endif

    pi_sfu_graph_load(tdmGraph);
    pi_time_wait_us(5);
    pi_sfu_audio_clock_set(CLK_AUD1, 1, 12000);
    denoise_enqueue_mem_out_transfers();
    denoise_enqueue_mem_in_transfers();
    if (curGraph != NULL && curGraph->graphNum == TRANSPARENCY_GRAPH)
    {
        enqueue_limiter_mem_out_transfers(limiterMemOutPort[0], curGraph, limiterMemOutSfuFcBuffers[0]);
        enqueue_limiter_mem_in_transfers(limiterMemInPort[0], curGraph, limiterMemInFcSfuBuffers[0]);
    }

    if (tdmGraphCase != RouteBoomMic && tdmGraphCase != Pinna)
    {
        pi_sfu_graph_load(modeGraph);
    }

    return I2STransmissionHandler(PI_I2S_IOCTL_START);
}
