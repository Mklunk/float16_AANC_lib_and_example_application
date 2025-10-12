#include "pmsis.h"
#include "sfu_pmsis_runtime.h"
#include "fal_audio_architecture.h"
#include "AdcLeft_L2_Descr.h"
#include "AdcRight_L2_Descr.h"
#include "AncG_L2_Descr.h"
#include "protectedTransparencyG_L2_Descr.h"
#include "LeftMicTestG.h"
#include "RightMicTestG.h"

// TDM MEM_IN/OUT values
#define SAMPLE_COUNT 1 // 16 samples per buffer
#define BUFF_SAMPLE_SIZE    sizeof(uint32_t)     // Number of bytes taken  by each audio sample
#define NB_BUFFERS          ( 2 )               // Double buffering
#define PORT_MEMOUT_NUMBER  ( 1 )  // 1 input mic
#define PORT_MEMIN_NUMBER   ( 1 )  // 1 output speaker
#define MODES_NUMBER   ( 3 )
#define NB_BUFF_OUT 2
#define NB_BUFF_IN 2
#define CHUNK_SIZE (FRAME_STEP * sizeof(float))

// ANC MEM_IN/OUT values
#define ANC_BUFFER_SIZE 1

// AANC MEM_OUT structure
typedef struct {
    pi_evt_t sfuOutEvent;
    pi_sfu_mem_port_t *port;
    pi_sfu_buffer_t buffers[2];
    volatile int bufferIdx;
    volatile int bufferCnt;
    pi_evt_t frameReadyEvent;
} AancSfuMemOut;

extern AancSfuMemOut aancOuterMicOut;
extern AancSfuMemOut aancInnerMicOut;

extern volatile uint32_t aanc_interrupt_call_count;

typedef enum {
    NormalTdmOperation,
    RouteExternalAudio,
    MuteExternalAudio,
    RouteBoomMic, 
    Pinna,
    RouteLeftBoard
} TdmGraphCase;

extern pi_evt_t proc_task_pdmin;

// OPENING SFU
pi_err_t open_sfu();
graph_ctx* getGraphCtx(uint8_t graphNum);
pi_sfu_graph_t* getGraph(uint8_t graphNum);
void setCurGraph(uint8_t newGraph);
void setPrevGraph(uint8_t oldGraph);
void set_graph_ctx(uint8_t graphNum, pi_sfu_graph_t *graph);
void set_tdm_graph(pi_sfu_graph_t *graph);

void setIsBoomMicRoutedThroughTDM(uint8_t isRouted);
uint8_t getIsBoomMicRoutedThroughTDM();

pi_err_t init_buffers();
pi_err_t init_aanc_buffers();
static void handle_mem_out_end(void * arg);
static void handle_mem_in_end(void *arg);
void retrieve_mem_ports();
void enqueue_mem_out_transfers();
void enqueue_aanc_mem_out_transfers();
void enqueue_mem_in_transfers();
void enqueue_leftTesterMic_out_transfers();
void enqueue_leftTesterMic_in_transfers();
void denoise_enqueue_mem_out_transfers();
void denoise_enqueue_mem_in_transfers();
void configureDenoiseMemInOut();
void denoise_mem_out_end();
void denoise_mem_in_end();

void switchGraph();
int getCurGraphNum();
pi_err_t graphBind(pi_sfu_graph_t* bindingGraph1, pi_sfu_graph_t* bindingGraph2, pi_sfu_graph_t* tdmGraph, pi_device_t *i2sDevice2);
pi_err_t graphBindMicTest(pi_sfu_graph_t* bindingGraph1, pi_sfu_graph_t* bindingGraph2, pi_sfu_graph_t* bindingGraph3, pi_sfu_graph_t* tdmGraph, pi_device_t *i2sDevice2, int microphoneTest, TdmGraphCase tdmGraphCase);
pi_err_t ancGBind(pi_sfu_graph_t* bindingGraph, int32_t fff, int32_t bff, int32_t fb, int32_t dac);
pi_err_t adcLGraphBind(pi_sfu_graph_t* bindingGraph, pi_device_t *i2sDevice2, int32_t extRadioIn, int32_t radioIn, int32_t boomMicIn, int32_t bluetoothIn, int32_t boomMicOut, int32_t bluetoothOut, TdmGraphCase tdmGraphCase);
pi_err_t adcRGraphBind(pi_sfu_graph_t* bindingGraph, pi_device_t *i2sDevice2, int32_t extRadioIn, int32_t radioIn, int32_t boomMicIn, int32_t bluetoothIn, int32_t extRadioOut, int32_t radioOut, TdmGraphCase tdmGraphCase);
pi_err_t protectedTransparencyGraphBind(pi_sfu_graph_t* bindingGraph, int32_t frontMic, int32_t rearMic, int32_t feedbackMic, int32_t dac);
pi_err_t microphoneTestGraphBind(pi_sfu_graph_t* bindingGraph, int32_t microphoneUnderTest, int32_t dac, uint8_t whichMicrophone);
static void handle_out_transfer_end(void *arg);
pi_err_t prepSFUForGraphSwitch(pi_sfu_graph_t* modeGraph, pi_sfu_graph_t* tdmGraph);
pi_err_t SFUStartNewGraph(pi_sfu_graph_t* modeGraph, pi_sfu_graph_t* tdmGraph);
pi_err_t SFUStartNewGraphMicTest(pi_sfu_graph_t* modeGraph, pi_sfu_graph_t* tdmGraph, int microphoneTest, TdmGraphCase tdmGraphCase);
