#ifndef __FAL_LIMITER_H__
#define __FAL_LIMITER_H__

#include "sfu_pmsis_runtime.h"
#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>

#define SAMPLING_RATE               (48000)  
#define FRAME_LENGTH                (1)
#define CIRCULAR_BUFFER_LENGTH      (64)
#define PEAK_VALUE                  (0.001)
#define PEAK_HOLD_LENGTH_MS         (1E3)
#define PEAK_HOLD_LENGTH_SAMPLES    (PEAK_HOLD_LENGTH_MS * 0.001 * SAMPLING_RATE)
#define ENVELOPE_ARRAY_LENGTH       (2)
#define GAIN_SMOOTHING_ARRAY_LENGTH (2)
#define LOCAL_MAX_LENGTH            (3)
#define LOCAL_MAX_SAMPLE_NUM        (2)
#define ALPHA_UP_0                  (2048) // FP (0.5)
#define ALPHA_UP_1                  (2048) // FP (0.5)
#define ALPHA_DOWN_0                (4085) // FP (0.997499942779541)
#define ALPHA_DOWN_1                (10) // FP (0.0024999380111694336)
#define K_LOW                       (2440) // FP (0.5956621170043945)
#define K_UP                        (5000) // FP (1.6788039207458496)
#define C0                          (0.2630133330821991)
#define C1                          (-1.792054533958435)
#define C2                          (4.927999287843704)
#define C3                          (-6.753062695264816)
#define C4                          (4.134763479232788)
#define C5                          (0.09782266616821289)
#define GAIN_SMOOTH_0               (4055) // FP (0.9900000095367432)
#define GAIN_SMOOTH_1               (41)// FP (0.009999871253967285)
#define Q_23_MAX                    (8388608)
#define Q_15_MAX                    (32767)

#define BAND_1_LIMITER_SHIFT        (4)
#define BAND_2_LIMITER_SHIFT        (3)
#define BAND_3_LIMITER_SHIFT        (3)
#define BAND_4_LIMITER_SHIFT        (3)
#define BAND_5_LIMITER_SHIFT        (3)
#define BAND_6_LIMITER_SHIFT        (0)
#define BAND_7_LIMITER_SHIFT        (0)

//! Might be a beter idea to seperate the configuration of the individual limiters from the required buffer and real time audio "plumming" (see below)
#define LIMITER_DMIC_SAMPLE_COUNT           (1)                             // Number of samples per buffer
#define LIMITER_MEMOUT_BUFF_SIZE            (LIMITER_DMIC_SAMPLE_COUNT)     // Number of audio sample in each MEMOUT buffer
#define LIMITER_MEMIN_BUFF_SIZE             (LIMITER_DMIC_SAMPLE_COUNT)     // Number of audio sample in each MEMIN buffer
#define LIMITER_BUFF_SAMPLE_SIZE            (sizeof(uint32_t))                // Number of bytes taken  by each audio sample
#define LIMITER_NUM_MEMOUT_BUFFERS_TEMP     (7)
#define LIMITER_NUM_MEMOUT_BUFFERS          (LIMITER_NUM_MEMOUT_BUFFERS_TEMP)   
#define LIMITER_NUM_BUF_IN_RING             (1)
#define LIMITER_NUM_GRAPHS                  (1)

#define NUM_B_COEFF  (3)

typedef enum {
    band1,
    band2,
    band3,
    band4,
    band5,
    band6,
    band7
} bandID_enum;

// Forward Declarations
struct FAL_Audio_Arch;
typedef struct graph_ctx graph_ctx;

// Structures
typedef struct FAL_Audio_Limiter
{
    int32_t peakValue;
    int32_t currentPeakValue;
    int32_t currentMultInvGain;
    int32_t envelopeArray[ENVELOPE_ARRAY_LENGTH];
    int32_t localMaxArray[LOCAL_MAX_LENGTH];
    int32_t gainSmoothingArray[GAIN_SMOOTHING_ARRAY_LENGTH];
    int32_t localMaximum;
    int32_t intermediaryGain;
    bool localMaximumBool;
    size_t peakHoldLength;
    size_t peakHoldLengthCounter;
} FAL_Audio_Limiter;

typedef struct limiterHandlerArg
{
    int portLocal;
    int32_t* TEMP_int32SamplePointerLocal;
    pi_sfu_buffer_t (*limiterMemOutSfuFcBuffersLocal)[LIMITER_NUM_BUF_IN_RING];
    pi_sfu_buffer_t (*limiterMemInFcSfuBuffersLocal)[LIMITER_NUM_BUF_IN_RING];
    struct FAL_Audio_Arch *audioArchitecturePointerLocal;
    bool* memOutUartFlagPointerLocal;
    int32_t* TEMP_DEBUG_int32_Sample_Input_Pointer_Local;
    int32_t* sampleOutputBufferPointer_Local;
    graph_ctx* currentGraphLocal;
    pi_sfu_mem_port_t *limiterMemOutPortLocal;
    pi_sfu_mem_port_t *limiterMemInPortLocal;
} limiterHandlerArg;

typedef struct FAL_Biquad_Cascade
{
    int16_t *currentBiquadSamplePointer;
    int16_t currentBiquadSample;
    int16_t *filteredBiquadSamplePointer;
    int16_t filteredBiquadSample;
    int16_t *inputDLPointer;
    int16_t inputDLPointerInitilizationValue;
    int16_t *outputDLPointer;
    int16_t outputDLPointerInitilizationValue;
    int16_t inputDL[NUM_B_COEFF];
    int16_t outputDL[(NUM_B_COEFF - 1)];
    const int16_t biquadBCoeff[NUM_B_COEFF];
    const int16_t biquadACoeff[(NUM_B_COEFF - 1)];
} FAL_Biquad_Cascade;

// Functions Prototypes
void audioArchPreformanceBenchmarkCounter
(
);

void fal_Audio_Limiter_Construct
( 
    FAL_Audio_Limiter *audioLimiter,
    float peakValue,
    size_t peakHoldLength,
    float currentPeakValue
);

void audio_Limiter_Process
(
    struct FAL_Audio_Arch *audioArchitecturePointer
);

int16_t audio_Limiter_Callback
( 
    const int16_t inputBuffer,
    void *audioArchitecturePointer,
    int port,
    bool *memOutUartFlagPointer
);

void handleLimiterMemOutEnd
(
    void * arg
);

void handleLimiterMemInEnd
(
    void * arg
);

void init_limiter_buffers
(
    pi_sfu_buffer_t (*limiterMemOutSfuFcBuffersLocal)[LIMITER_NUM_BUF_IN_RING],
    pi_sfu_buffer_t (*limiterMemInSfuFcBuffersLocal)[LIMITER_NUM_BUF_IN_RING],
    pi_evt_t *limiterMemOutSfuFcTaskLocal,
    pi_evt_t *limiterMemInSfuFcTaskLocal,
    limiterHandlerArg **limiterArgPointerLocal
);

void enqueue_limiter_mem_out_transfers
(
    pi_sfu_mem_port_t **limiterMemOutPortLocal, 
    graph_ctx* currentGraphLocal, 
    pi_sfu_buffer_t (*limiterMemOutSfuFcBuffersLocal)[LIMITER_NUM_BUF_IN_RING]
);

void enqueue_limiter_mem_in_transfers
(
    pi_sfu_mem_port_t **limiterMemInPortLocal, 
    graph_ctx* currentGraphLocal, 
    pi_sfu_buffer_t (*limiterMemInFcSfuBuffersLocal)[LIMITER_NUM_BUF_IN_RING]
);

void bind_limiter_ports
(
    pi_sfu_mem_port_t **limiterMemOutPortLocal, 
    pi_sfu_mem_port_t **limiterMemInPortLocal,
    graph_ctx* currentGraphLocal,
    int graphIndex
);

void initLimiter
(
);

void setupLimiterBuffers
(
);

void biquadFilterCallback
(
    FAL_Biquad_Cascade *testBiquadLocal,
    int stage
);

void initMultiRateMixers
(
);

void initBiquadstage2SubStage1UpHaFilter
(
);

void initBiquadstage2SubStage1UpHbFilter
(
);

void initBiquadstage3SubStage1UpHaFilter
(
);

void initBiquadstage3SubStage1UpHbFilter
(
);

void initBiquadstage4SubStage1UpHaFilter
(
);

void initBiquadstage4SubStage1UpHbFilter
(
);

void initBiquadstage5SubStage1UpHaFilter
(
);

void initBiquadstage5SubStage1UpHbFilter
(
);

void initBiquadstage6SubStage1UpHaFilter
(
);

void initBiquadstage6SubStage1UpHbFilter
(
);

void initBiquadstage7SubStage1UpHaFilter
(
);

void initBiquadstage7SubStage1UpHbFilter
(
);

void initBiquadstage8SubStage1UpHaFilter
(
);

void initBiquadstage8SubStage1UpHbFilter
(
);

void initBiquadstage1SubStage1HaFilter
(
);

void initBiquadstage1SubStage1HbFilter
(
);

void initBiquadstage2SubStage1HaFilter
(
);

void initBiquadstage2SubStage1HbFilter
(
);

void initBiquadstage3SubStage1HaFilter
(
);

void initBiquadstage3SubStage1HbFilter
(
);

void initBiquadstage4SubStage1HaFilter
(
);

void initBiquadstage4SubStage1HbFilter
(
);

void initBiquadstage5SubStage1HaFilter
(
);

void initBiquadstage5SubStage1HbFilter
(
);

void initBiquadstage6SubStage1HaFilter
(
);

void initBiquadstage6SubStage1HbFilter
(
);

void initBiquadstage7SubStage1HaFilter
(
);

void initBiquadstage7SubStage1HbFilter
(
);

void initBiquadstage8SubStage1HaFilter
(
);

void initBiquadstage8SubStage1HbFilter
(
);

extern int fir_filt_circ_buff_typed(const int b[111], int x, int z[111],
    short *p);

extern void biquad_filt_circ_buff_typed(const short b[3], const short a[2],
                                        short inputSample, short inputDL[3],
                                        short outputDL[2],
                                        short *inputDLPointer,
                                        short *outputDLPointer);

extern limiterHandlerArg *limiterArgPointer[LIMITER_NUM_GRAPHS][LIMITER_NUM_MEMOUT_BUFFERS];
extern pi_sfu_buffer_t limiterMemOutSfuFcBuffers[LIMITER_NUM_GRAPHS][LIMITER_NUM_MEMOUT_BUFFERS][LIMITER_NUM_BUF_IN_RING];
extern pi_sfu_buffer_t limiterMemInFcSfuBuffers[LIMITER_NUM_GRAPHS][LIMITER_NUM_MEMOUT_BUFFERS][LIMITER_NUM_BUF_IN_RING];
extern pi_sfu_mem_port_t *limiterMemOutPort[LIMITER_NUM_GRAPHS][LIMITER_NUM_MEMOUT_BUFFERS];
extern pi_sfu_mem_port_t *limiterMemInPort[LIMITER_NUM_GRAPHS][LIMITER_NUM_MEMOUT_BUFFERS];

#endif // __FAL_LIMITER_H__