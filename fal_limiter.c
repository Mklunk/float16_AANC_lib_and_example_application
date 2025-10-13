#include "fal_limiter.h"
#include "fal_audio_architecture.h"
#include "graphs.h"
#include "Gap.h"
#include "fal_logging.h"
#include <string.h>
#include <math.h>

#define MAX_int32_T INT32_MAX
#define MIN_int32_T INT32_MIN
#define MAX_int64_T INT64_MAX
#define MIN_int64_T INT64_MIN

#define NUM_BIQUAD_STAGES_STAGE1_SUBSTAGE1_HA_FILTER  (2)
#define NUM_BIQUAD_STAGES_STAGE1_SUBSTAGE1_HB_FILTER  (2)  
#define NUM_BIQUAD_STAGES_STAGE2_SUBSTAGE1_HA_FILTER  (2)
#define NUM_BIQUAD_STAGES_STAGE2_SUBSTAGE1_HB_FILTER  (2)  
#define NUM_BIQUAD_STAGES_STAGE3_SUBSTAGE1_HA_FILTER  (2)
#define NUM_BIQUAD_STAGES_STAGE3_SUBSTAGE1_HB_FILTER  (2)  
#define NUM_BIQUAD_STAGES_STAGE4_SUBSTAGE1_HA_FILTER  (2)
#define NUM_BIQUAD_STAGES_STAGE4_SUBSTAGE1_HB_FILTER  (2)  
#define NUM_BIQUAD_STAGES_STAGE5_SUBSTAGE1_HA_FILTER  (2)
#define NUM_BIQUAD_STAGES_STAGE5_SUBSTAGE1_HB_FILTER  (2)  
#define NUM_BIQUAD_STAGES_STAGE6_SUBSTAGE1_HA_FILTER  (2)
#define NUM_BIQUAD_STAGES_STAGE6_SUBSTAGE1_HB_FILTER  (2)  
#define NUM_BIQUAD_STAGES_STAGE7_SUBSTAGE1_HA_FILTER  (2)
#define NUM_BIQUAD_STAGES_STAGE7_SUBSTAGE1_HB_FILTER  (2)  
#define NUM_BIQUAD_STAGES_STAGE8_SUBSTAGE1_HA_FILTER  (2)
#define NUM_BIQUAD_STAGES_STAGE8_SUBSTAGE1_HB_FILTER  (2)  

// turns individual bands on or off. If off, transparency will not pass through to the DAC
#define ENABLE_BAND_7                                 (1)
#define ENABLE_BAND_6                                 (1)
#define ENABLE_BAND_5                                 (1)
#define ENABLE_BAND_4                                 (1)
#define ENABLE_BAND_3                                 (1)
#define ENABLE_BAND_2                                 (1)
#define ENABLE_BAND_1                                 (1)

// turns the limiter on or off. If off, limiting will not be applied to the band
#define ENABLE_LIMITER_BAND_7                         (1) 
#define ENABLE_LIMITER_BAND_6                         (1)
#define ENABLE_LIMITER_BAND_5                         (1)
#define ENABLE_LIMITER_BAND_4                         (1)
#define ENABLE_LIMITER_BAND_3                         (1)
#define ENABLE_LIMITER_BAND_2                         (1)
#define ENABLE_LIMITER_BAND_1                         (1)

#ifdef ENABLE_BAND_9
    static const int32_t band9Enable = 1;
#else
    static const int32_t band9Enable = 0;
#endif
#ifdef ENABLE_BAND_8
    static const int32_t band8Enable = 1;
#else
    static const int32_t band8Enable = 0;
#endif
#ifdef ENABLE_BAND_7
    static const int32_t band7Enable = 1;
#else
    static const int32_t band7Enable = 0;
#endif
#ifdef ENABLE_BAND_6
    static const int32_t band6Enable = 1;
#else
    static const int32_t band6Enable = 0;
#endif
#ifdef ENABLE_BAND_5
    static const int32_t band5Enable = 1;
#else
    static const int32_t band5Enable = 0;
#endif
#ifdef ENABLE_BAND_4
    static const int32_t band4Enable = 1;
#else
    static const int32_t band4Enable = 0;
#endif
#ifdef ENABLE_BAND_3
    static const int32_t band3Enable = 1;
#else
    static const int32_t band3Enable = 0;
#endif
#ifdef ENABLE_BAND_2
    static const int32_t band2Enable = 1;
#else
    static const int32_t band2Enable = 0;
#endif
#ifdef ENABLE_BAND_1
    static const int32_t band1Enable = 1;
#else
    static const int32_t band1Enable = 0;
#endif

// GLOBAL PREFORMANCE COUNTERS
#define CYCLE_COUNTER_ENABLE (1)
#define CYCLE_COUNTER_LENGTH_SECS (1)
extern float active_cycles;
extern float cycles;
static int32_t cycleCounter = 0;
static int8_t preformanceTraceFlag = 0;

//! TO DO: Rename NUM_MEMOUT_BUFFERS... to num of limiters
static int32_t* sampleOutputBufferPointer[LIMITER_NUM_GRAPHS][LIMITER_NUM_MEMOUT_BUFFERS];
static int32_t sampleOutputBuffer[LIMITER_NUM_GRAPHS][LIMITER_NUM_MEMOUT_BUFFERS];
static FAL_Circular_Buffer *circularBuffer[LIMITER_NUM_GRAPHS][LIMITER_NUM_MEMOUT_BUFFERS];
static size_t cBufferLength = CIRCULAR_BUFFER_LENGTH;
static FAL_Audio_Limiter *audioLimiter[LIMITER_NUM_GRAPHS][LIMITER_NUM_MEMOUT_BUFFERS];
static float peakValue = PEAK_VALUE;
static float currentPeakValue;
static size_t peakHoldLength = PEAK_HOLD_LENGTH_SAMPLES;
static FAL_Audio_Arch *audioArchitecturePointer[LIMITER_NUM_GRAPHS][LIMITER_NUM_MEMOUT_BUFFERS];
static limiterHandlerArg limiterArg[LIMITER_NUM_GRAPHS][LIMITER_NUM_MEMOUT_BUFFERS];
static volatile bool* memOutUartFlagPointer;
static FAL_Audio_Arch audioArchitecture[LIMITER_NUM_MEMOUT_BUFFERS];
static FAL_Biquad_Cascade stage2SubStage1UpHaFilter[NUM_BIQUAD_STAGES_STAGE2_SUBSTAGE1_HA_FILTER];
static FAL_Biquad_Cascade stage2SubStage1UpHbFilter[NUM_BIQUAD_STAGES_STAGE2_SUBSTAGE1_HB_FILTER];
static FAL_Biquad_Cascade stage3SubStage1UpHaFilter[NUM_BIQUAD_STAGES_STAGE3_SUBSTAGE1_HA_FILTER];
static FAL_Biquad_Cascade stage3SubStage1UpHbFilter[NUM_BIQUAD_STAGES_STAGE3_SUBSTAGE1_HB_FILTER];
static FAL_Biquad_Cascade stage4SubStage1UpHaFilter[NUM_BIQUAD_STAGES_STAGE4_SUBSTAGE1_HA_FILTER];
static FAL_Biquad_Cascade stage4SubStage1UpHbFilter[NUM_BIQUAD_STAGES_STAGE4_SUBSTAGE1_HB_FILTER];
static FAL_Biquad_Cascade stage5SubStage1UpHaFilter[NUM_BIQUAD_STAGES_STAGE5_SUBSTAGE1_HA_FILTER];
static FAL_Biquad_Cascade stage5SubStage1UpHbFilter[NUM_BIQUAD_STAGES_STAGE5_SUBSTAGE1_HB_FILTER];
static FAL_Biquad_Cascade stage6SubStage1UpHaFilter[NUM_BIQUAD_STAGES_STAGE6_SUBSTAGE1_HA_FILTER];
static FAL_Biquad_Cascade stage6SubStage1UpHbFilter[NUM_BIQUAD_STAGES_STAGE6_SUBSTAGE1_HB_FILTER];
static FAL_Biquad_Cascade stage7SubStage1UpHaFilter[NUM_BIQUAD_STAGES_STAGE7_SUBSTAGE1_HA_FILTER];
static FAL_Biquad_Cascade stage7SubStage1UpHbFilter[NUM_BIQUAD_STAGES_STAGE7_SUBSTAGE1_HB_FILTER];
static FAL_Biquad_Cascade stage8SubStage1UpHaFilter[NUM_BIQUAD_STAGES_STAGE8_SUBSTAGE1_HA_FILTER];
static FAL_Biquad_Cascade stage8SubStage1UpHbFilter[NUM_BIQUAD_STAGES_STAGE8_SUBSTAGE1_HB_FILTER];
static FAL_Biquad_Cascade stage1SubStage1HaFilter[NUM_BIQUAD_STAGES_STAGE1_SUBSTAGE1_HA_FILTER];
static FAL_Biquad_Cascade stage1SubStage1HbFilter[NUM_BIQUAD_STAGES_STAGE1_SUBSTAGE1_HB_FILTER];
static FAL_Biquad_Cascade stage2SubStage1HaFilter[NUM_BIQUAD_STAGES_STAGE2_SUBSTAGE1_HA_FILTER];
static FAL_Biquad_Cascade stage2SubStage1HbFilter[NUM_BIQUAD_STAGES_STAGE2_SUBSTAGE1_HB_FILTER];
static FAL_Biquad_Cascade stage3SubStage1HaFilter[NUM_BIQUAD_STAGES_STAGE3_SUBSTAGE1_HA_FILTER];
static FAL_Biquad_Cascade stage3SubStage1HbFilter[NUM_BIQUAD_STAGES_STAGE3_SUBSTAGE1_HB_FILTER];
static FAL_Biquad_Cascade stage4SubStage1HaFilter[NUM_BIQUAD_STAGES_STAGE4_SUBSTAGE1_HA_FILTER];
static FAL_Biquad_Cascade stage4SubStage1HbFilter[NUM_BIQUAD_STAGES_STAGE4_SUBSTAGE1_HB_FILTER];
static FAL_Biquad_Cascade stage5SubStage1HaFilter[NUM_BIQUAD_STAGES_STAGE5_SUBSTAGE1_HA_FILTER];
static FAL_Biquad_Cascade stage5SubStage1HbFilter[NUM_BIQUAD_STAGES_STAGE5_SUBSTAGE1_HB_FILTER];
static FAL_Biquad_Cascade stage6SubStage1HaFilter[NUM_BIQUAD_STAGES_STAGE6_SUBSTAGE1_HA_FILTER];
static FAL_Biquad_Cascade stage6SubStage1HbFilter[NUM_BIQUAD_STAGES_STAGE6_SUBSTAGE1_HB_FILTER];
static FAL_Biquad_Cascade stage7SubStage1HaFilter[NUM_BIQUAD_STAGES_STAGE7_SUBSTAGE1_HA_FILTER];
static FAL_Biquad_Cascade stage7SubStage1HbFilter[NUM_BIQUAD_STAGES_STAGE7_SUBSTAGE1_HB_FILTER];
static FAL_Biquad_Cascade stage8SubStage1HaFilter[NUM_BIQUAD_STAGES_STAGE8_SUBSTAGE1_HA_FILTER];
static FAL_Biquad_Cascade stage8SubStage1HbFilter[NUM_BIQUAD_STAGES_STAGE8_SUBSTAGE1_HB_FILTER];
static int8_t resampler12To6kHzCount = 0;
static int8_t resampler6To3kHzCount = 0;
static int8_t resampler3To1_5kHzCount = 0;
static int8_t resampler1_5To750HzCount = 0;
static int8_t resampler750To375HzCount = 0;
static int8_t resampler375To187_5HzCount = 0;
static int8_t resampler187_5To93_75HzCount = 0;

static int32_t* intermediaryOutputMixerPointer;
static int32_t intermediaryOutputMixer;
//! TO DO: Move these to a seperate header... make sure the right storage class is selected...
static const int16_t b_stage1SubStage1Ha[NUM_BIQUAD_STAGES_STAGE1_SUBSTAGE1_HA_FILTER][NUM_B_COEFF] =
{
    {
        0xeb64,
        0x4000,
        0x0000
    },
    {
        0x19fd,
        0xcb7d,
        0x4000
    }
};
static const int16_t a_stage1SubStage1Ha[NUM_BIQUAD_STAGES_STAGE1_SUBSTAGE1_HA_FILTER][(NUM_B_COEFF - 1)] =
{
    {
        0xeb64,
        0x0000
    },
    {
        0xcb7d,
        0x19fd
    }
};
static const int16_t b_stage1SubStage1Hb[NUM_BIQUAD_STAGES_STAGE1_SUBSTAGE1_HB_FILTER][NUM_B_COEFF] =
{
    {
        0x0bc0,
        0xd3cc,
        0x4000
    },
    {
        0x307e,
        0xbe5b,
        0x4000
    }
};
static const int16_t a_stage1SubStage1Hb[NUM_BIQUAD_STAGES_STAGE1_SUBSTAGE1_HB_FILTER][(NUM_B_COEFF - 1)] =
{
    {
        0xd3cc,
        0x0bc0
    },
    {
        0xbe5b,
        0x307e
    }
};

//! TO DO: If these filters aren't being used... remove them (filter coef that is...)
static const int16_t b_stage2SubStage1Ha[NUM_BIQUAD_STAGES_STAGE2_SUBSTAGE1_HA_FILTER][NUM_B_COEFF] =
{
    {
        0x0000,
        0x4000,
        0x0000
    },
    {
        0x1f38,
        0x0000,
        0x4000
    }
};
static const int16_t a_stage2SubStage1Ha[NUM_BIQUAD_STAGES_STAGE2_SUBSTAGE1_HA_FILTER][(NUM_B_COEFF - 1)] =
{
    {
        0x0000,
        0x0000
    },
    {
        0x0000,
        0x1f38
    }
};
static const int16_t b_stage2SubStage1Hb[NUM_BIQUAD_STAGES_STAGE2_SUBSTAGE1_HB_FILTER][NUM_B_COEFF] =
{
    {
        0x09fe,
        0x0000,
        0x4000
    },
    {
        0x34d8,
        0x0000,
        0x4000
    }
};
static const int16_t a_stage2SubStage1Hb[NUM_BIQUAD_STAGES_STAGE2_SUBSTAGE1_HB_FILTER][(NUM_B_COEFF - 1)] =
{
    {
        0x0000,
        0x09fe
    },
    {
        0x0000,
        0x34d8
    }
};
static const int16_t b_stage3SubStage1Ha[NUM_BIQUAD_STAGES_STAGE3_SUBSTAGE1_HA_FILTER][NUM_B_COEFF] =
{
    {
        0x0000,
        0x4000,
        0x0000
    },
    {
        0x1f38,
        0x0000,
        0x4000
    }
};
static const int16_t a_stage3SubStage1Ha[NUM_BIQUAD_STAGES_STAGE3_SUBSTAGE1_HA_FILTER][(NUM_B_COEFF - 1)] =
{
    {
        0x0000,
        0x0000
    },
    {
        0x0000,
        0x1f38
    }
};
static const int16_t b_stage3SubStage1Hb[NUM_BIQUAD_STAGES_STAGE3_SUBSTAGE1_HB_FILTER][NUM_B_COEFF] =
{
    {
        0x09fe,
        0x0000,
        0x4000
    },
    {
        0x34d8,
        0x0000,
        0x4000
    }
};
static const int16_t a_stage3SubStage1Hb[NUM_BIQUAD_STAGES_STAGE3_SUBSTAGE1_HB_FILTER][(NUM_B_COEFF - 1)] =
{
    {
        0x0000,
        0x09fe
    },
    {
        0x0000,
        0x34d8
    }
};
static const int16_t b_stage4SubStage1Ha[NUM_BIQUAD_STAGES_STAGE4_SUBSTAGE1_HA_FILTER][NUM_B_COEFF] =
{
    {
        0x0000,
        0x4000,
        0x0000
    },
    {
        0x1f38,
        0x0000,
        0x4000
    }
};
static const int16_t a_stage4SubStage1Ha[NUM_BIQUAD_STAGES_STAGE4_SUBSTAGE1_HA_FILTER][(NUM_B_COEFF - 1)] =
{
    {
        0x0000,
        0x0000
    },
    {
        0x0000,
        0x1f38
    }
};
static const int16_t b_stage4SubStage1Hb[NUM_BIQUAD_STAGES_STAGE4_SUBSTAGE1_HB_FILTER][NUM_B_COEFF] =
{
    {
        0x09fe,
        0x0000,
        0x4000
    },
    {
        0x34d8,
        0x0000,
        0x4000
    }
};
static const int16_t a_stage4SubStage1Hb[NUM_BIQUAD_STAGES_STAGE4_SUBSTAGE1_HB_FILTER][(NUM_B_COEFF - 1)] =
{
    {
        0x0000,
        0x09fe
    },
    {
        0x0000,
        0x34d8
    }
};
static const int16_t b_stage5SubStage1Ha[NUM_BIQUAD_STAGES_STAGE5_SUBSTAGE1_HA_FILTER][NUM_B_COEFF] =
{
    {
        0x0000,
        0x4000,
        0x0000
    },
    {
        0x1f38,
        0x0000,
        0x4000
    }
};
static const int16_t a_stage5SubStage1Ha[NUM_BIQUAD_STAGES_STAGE5_SUBSTAGE1_HA_FILTER][(NUM_B_COEFF - 1)] =
{
    {
        0x0000,
        0x0000
    },
    {
        0x0000,
        0x1f38
    }
};
static const int16_t b_stage5SubStage1Hb[NUM_BIQUAD_STAGES_STAGE5_SUBSTAGE1_HB_FILTER][NUM_B_COEFF] =
{
    {
        0x09fe,
        0x0000,
        0x4000
    },
    {
        0x34d8,
        0x0000,
        0x4000
    }
};
static const int16_t a_stage5SubStage1Hb[NUM_BIQUAD_STAGES_STAGE5_SUBSTAGE1_HB_FILTER][(NUM_B_COEFF - 1)] =
{
    {
        0x0000,
        0x09fe
    },
    {
        0x0000,
        0x34d8
    }
};static const int16_t b_stage6SubStage1Ha[NUM_BIQUAD_STAGES_STAGE6_SUBSTAGE1_HA_FILTER][NUM_B_COEFF] =
{
    {
        0x0000,
        0x4000,
        0x0000
    },
    {
        0x1f38,
        0x0000,
        0x4000
    }
};
static const int16_t a_stage6SubStage1Ha[NUM_BIQUAD_STAGES_STAGE6_SUBSTAGE1_HA_FILTER][(NUM_B_COEFF - 1)] =
{
    {
        0x0000,
        0x0000
    },
    {
        0x0000,
        0x1f38
    }
};
static const int16_t b_stage6SubStage1Hb[NUM_BIQUAD_STAGES_STAGE6_SUBSTAGE1_HB_FILTER][NUM_B_COEFF] =
{
    {
        0x09fe,
        0x0000,
        0x4000
    },
    {
        0x34d8,
        0x0000,
        0x4000
    }
};
static const int16_t a_stage6SubStage1Hb[NUM_BIQUAD_STAGES_STAGE6_SUBSTAGE1_HB_FILTER][(NUM_B_COEFF - 1)] =
{
    {
        0x0000,
        0x09fe
    },
    {
        0x0000,
        0x34d8
    }
};
static const int16_t b_stage7SubStage1Ha[NUM_BIQUAD_STAGES_STAGE7_SUBSTAGE1_HA_FILTER][NUM_B_COEFF] =
{
    {
        0x0000,
        0x4000,
        0x0000
    },
    {
        0x1f38,
        0x0000,
        0x4000
    }
};
static const int16_t a_stage7SubStage1Ha[NUM_BIQUAD_STAGES_STAGE7_SUBSTAGE1_HA_FILTER][(NUM_B_COEFF - 1)] =
{
    {
        0x0000,
        0x0000
    },
    {
        0x0000,
        0x1f38
    }
};
static const int16_t b_stage7SubStage1Hb[NUM_BIQUAD_STAGES_STAGE7_SUBSTAGE1_HB_FILTER][NUM_B_COEFF] =
{
    {
        0x09fe,
        0x0000,
        0x4000
    },
    {
        0x34d8,
        0x0000,
        0x4000
    }
};
static const int16_t a_stage7SubStage1Hb[NUM_BIQUAD_STAGES_STAGE7_SUBSTAGE1_HB_FILTER][(NUM_B_COEFF - 1)] =
{
    {
        0x0000,
        0x09fe
    },
    {
        0x0000,
        0x34d8
    }
};
static const int16_t b_stage8SubStage1Ha[NUM_BIQUAD_STAGES_STAGE8_SUBSTAGE1_HA_FILTER][NUM_B_COEFF] =
{
    {
        0x0000,
        0x4000,
        0x0000
    },
    {
        0x1f38,
        0x0000,
        0x4000
    }
};
static const int16_t a_stage8SubStage1Ha[NUM_BIQUAD_STAGES_STAGE8_SUBSTAGE1_HA_FILTER][(NUM_B_COEFF - 1)] =
{
    {
        0x0000,
        0x0000
    },
    {
        0x0000,
        0x1f38
    }
};
static const int16_t b_stage8SubStage1Hb[NUM_BIQUAD_STAGES_STAGE8_SUBSTAGE1_HB_FILTER][NUM_B_COEFF] =
{
    {
        0x09fe,
        0x0000,
        0x4000
    },
    {
        0x34d8,
        0x0000,
        0x4000
    }
};
static const int16_t a_stage8SubStage1Hb[NUM_BIQUAD_STAGES_STAGE8_SUBSTAGE1_HB_FILTER][(NUM_B_COEFF - 1)] =
{
    {
        0x0000,
        0x09fe
    },
    {
        0x0000,
        0x34d8
    }
};

static pi_evt_t limiterMemOutSfuFcTask[LIMITER_NUM_GRAPHS][LIMITER_NUM_MEMOUT_BUFFERS];
static pi_evt_t limiterMemInSfuFcTask[LIMITER_NUM_GRAPHS][LIMITER_NUM_MEMOUT_BUFFERS];

limiterHandlerArg *limiterArgPointer[LIMITER_NUM_GRAPHS][LIMITER_NUM_MEMOUT_BUFFERS];
pi_sfu_buffer_t limiterMemOutSfuFcBuffers[LIMITER_NUM_GRAPHS][LIMITER_NUM_MEMOUT_BUFFERS][LIMITER_NUM_BUF_IN_RING];
pi_sfu_buffer_t limiterMemInFcSfuBuffers[LIMITER_NUM_GRAPHS][LIMITER_NUM_MEMOUT_BUFFERS][LIMITER_NUM_BUF_IN_RING];

pi_sfu_mem_port_t *limiterMemOutPort[LIMITER_NUM_GRAPHS][LIMITER_NUM_MEMOUT_BUFFERS];
pi_sfu_mem_port_t *limiterMemInPort[LIMITER_NUM_GRAPHS][LIMITER_NUM_MEMOUT_BUFFERS];

static inline int16_t saturationInt32Int16(int32_t inputSample)
{
    if (inputSample > INT16_MAX)
    {
        return INT16_MAX;
    }
    else if (inputSample < INT16_MIN)
    {
        return INT16_MIN;
    }
    else
    {
        return (int16_t) inputSample;
    }
}

static inline int16_t applyInputGain(int8_t bandID, int16_t currentSample)
{
    switch (bandID) {
        case 0:
            return saturationInt32Int16(gap_mulsN(currentSample, 4096, 12));
        break;
        case 1:
            return saturationInt32Int16(gap_mulsN(currentSample, 4096, 12));
        break;
        case 2:
            return saturationInt32Int16(gap_mulsN(currentSample, 4096, 12));
        break;
        case 3:
            return saturationInt32Int16(gap_mulsN(currentSample, 4096, 12));
        break;
        case 4:
            return saturationInt32Int16(gap_mulsN(currentSample, 4096, 12));
        break;
        case 5:
            return saturationInt32Int16(gap_mulsN(currentSample, 4096, 12));
        break;
        case 6:
            return saturationInt32Int16(gap_mulsN(currentSample, 4096, 12));
        break;
        default:
            LOG_PRINT("Error: No Matching BandID\n");
        break;
    }
return 0;
};

void fal_Audio_Limiter_Construct
( 
    FAL_Audio_Limiter *audioLimiter,
    float peakValue,
    size_t peakHoldLength,
    float currentPeakValue
)
{
    audioLimiter->peakValue = peakValue;
    audioLimiter->currentMultInvGain = 1;
    audioLimiter->peakHoldLength = peakHoldLength;
    audioLimiter->currentPeakValue = peakValue;
    audioLimiter->peakHoldLengthCounter = 0;
    audioLimiter->localMaximum = 0;
    audioLimiter->localMaximumBool = false;
    audioLimiter->intermediaryGain = 1;
    memset(audioLimiter->envelopeArray, 0, sizeof(audioLimiter->envelopeArray));
    memset(audioLimiter->localMaxArray, 0, sizeof(audioLimiter->localMaxArray));
    memset(audioLimiter->gainSmoothingArray, 0, sizeof(audioLimiter->gainSmoothingArray));
}

void audio_Limiter_Process
(
    FAL_Audio_Arch *audioArchitecturePointer
)
{
    // Applying pre-limiter gain
    // *(audioArchitecturePointer->circularBuffer->readPointer) = applyInputGain(audioArchitecturePointer->bandID, *(audioArchitecturePointer->circularBuffer->readPointer));

    // Promoting input sample to int32_t
    int32_t intermediatryInputSample = (int32_t)*(audioArchitecturePointer->circularBuffer->readPointer);

    // Switch statement to apply PRE-Limiter Gain (every integer represents 6 dB of more *aggressive limiting)
    // +2 -> 12 dB --- -2 -> -12 dB (begins limiting 12 dB SOFTER and 12 dB LOUDER, respectivly)
    // An interger INCREASE, raises the level of the sample entering the limiter
    switch (audioArchitecturePointer->bandID)
    {
    case band1:
        intermediatryInputSample = intermediatryInputSample << BAND_1_LIMITER_SHIFT;
        break;
    case band2:
        intermediatryInputSample = intermediatryInputSample << BAND_2_LIMITER_SHIFT;
        break;
    case band3:
        intermediatryInputSample = intermediatryInputSample << BAND_3_LIMITER_SHIFT;
        break;
    case band4:
        intermediatryInputSample = intermediatryInputSample << BAND_4_LIMITER_SHIFT;
        break;
    case band5:
        intermediatryInputSample = intermediatryInputSample << BAND_5_LIMITER_SHIFT;
        break;
    case band6:
        intermediatryInputSample = intermediatryInputSample << BAND_6_LIMITER_SHIFT;
        break;
    case band7:
        intermediatryInputSample = intermediatryInputSample << BAND_7_LIMITER_SHIFT;
        break;
    default:
        LOG_PRINT("Error: bandID does not exisit\n");
        break;
    }

    // /* ENVELOPE ESTIMATION */
    /* Pushing Current Read Sample onto Local Max Length Array */
    for (size_t index = 1; index < LOCAL_MAX_LENGTH; index++)
    {
        audioArchitecturePointer->audioLimiter->localMaxArray[index - 1] = audioArchitecturePointer->audioLimiter->localMaxArray[index];            
    }
    //! TO DO: Watch out for overflow with Bit depth gain comp
    audioArchitecturePointer->audioLimiter->localMaxArray[LOCAL_MAX_LENGTH - 1] = gap_abs(intermediatryInputSample);

    /* Calculating Local Maximum Bool */
    audioArchitecturePointer->audioLimiter->localMaximumBool = true;
    for (size_t index = 0; index < LOCAL_MAX_LENGTH; index++)
    {
        if (index != LOCAL_MAX_SAMPLE_NUM)
        {
            if (audioArchitecturePointer->audioLimiter->localMaxArray[index] > audioArchitecturePointer->audioLimiter->localMaxArray[LOCAL_MAX_SAMPLE_NUM])
            {
                audioArchitecturePointer->audioLimiter->localMaximumBool = false;
                break;
            }
        }
    }

    /* Setting Local Maximum*/
    if (audioArchitecturePointer->audioLimiter->localMaximumBool)
    {
        audioArchitecturePointer->audioLimiter->localMaximum =  audioArchitecturePointer->audioLimiter->localMaxArray[LOCAL_MAX_SAMPLE_NUM];
    }

    /* Envelolpe Smoothing */
    if (audioArchitecturePointer->audioLimiter->localMaximum > audioArchitecturePointer->audioLimiter->envelopeArray[0])
    {
        int32_t intermediateEnvelopeSample = ((audioArchitecturePointer->audioLimiter->envelopeArray[0] * ALPHA_UP_0) >> 12) + ((audioArchitecturePointer->audioLimiter->localMaximum * ALPHA_UP_1) >> 12);
        audioArchitecturePointer->audioLimiter->envelopeArray[1] = intermediateEnvelopeSample;
    } 
    else
    {        
        int32_t intermediateEnvelopeSample = ((audioArchitecturePointer->audioLimiter->envelopeArray[0] * ALPHA_DOWN_0) >> 12) + ((audioArchitecturePointer->audioLimiter->localMaximum * ALPHA_DOWN_1) >> 12);
        audioArchitecturePointer->audioLimiter->envelopeArray[1] = intermediateEnvelopeSample;
    }

    //! TO DO: Add back in elbow region... removed for computation savings temp
    /* Gain Computation */
    if (audioArchitecturePointer->audioLimiter->envelopeArray[1] > K_UP)
    {
        int32_t intermediaryNumerator32Bit = (1<<24);
        int32_t intermediaryGainValue32Bit = intermediaryNumerator32Bit / audioArchitecturePointer->audioLimiter->envelopeArray[1];
        audioArchitecturePointer->audioLimiter->intermediaryGain = intermediaryGainValue32Bit;
    }
    else{
        audioArchitecturePointer->audioLimiter->intermediaryGain = 4096;
    }

    /* Gain Smoothing */
    audioArchitecturePointer->audioLimiter->gainSmoothingArray[1] = ((audioArchitecturePointer->audioLimiter->gainSmoothingArray[0] * GAIN_SMOOTH_0) >> 12) + ((audioArchitecturePointer->audioLimiter->intermediaryGain * GAIN_SMOOTH_1) >> 12);
    intermediatryInputSample = ((intermediatryInputSample * audioArchitecturePointer->audioLimiter->gainSmoothingArray[1] >> 12));

    audioArchitecturePointer->audioLimiter->gainSmoothingArray[0] = audioArchitecturePointer->audioLimiter->gainSmoothingArray[1];
    audioArchitecturePointer->audioLimiter->envelopeArray[0] = audioArchitecturePointer->audioLimiter->envelopeArray[1];

    switch (audioArchitecturePointer->bandID)
    {
    case band1:
        intermediatryInputSample = intermediatryInputSample >> BAND_1_LIMITER_SHIFT;
        break;
    case band2:
        intermediatryInputSample = intermediatryInputSample >> BAND_2_LIMITER_SHIFT;
        break;
    case band3:
        intermediatryInputSample = intermediatryInputSample >> BAND_3_LIMITER_SHIFT;
        break;
    case band4:
        intermediatryInputSample = intermediatryInputSample >> BAND_4_LIMITER_SHIFT;
        break;
    case band5:
        intermediatryInputSample = intermediatryInputSample >> BAND_5_LIMITER_SHIFT;
        break;
    case band6:
        intermediatryInputSample = intermediatryInputSample >> BAND_6_LIMITER_SHIFT;
        break;
    case band7:
        intermediatryInputSample = intermediatryInputSample >> BAND_7_LIMITER_SHIFT;
        break;
    default:
        LOG_PRINT("Error: bandID does not exisit\n");
        break;
    }

    *(audioArchitecturePointer->circularBuffer->readPointer) = saturationInt32Int16(intermediatryInputSample);
}

int16_t audio_Limiter_Callback
( 
    const int16_t inputBuffer,
    void *audioArchitecturePointer,
    int port,
    bool *memOutUartFlagPointer
)
{
    *memOutUartFlagPointer = true;
    int16_t inputBufferLocal = inputBuffer;
    int16_t inputSampleFloat = inputBufferLocal;
    int16_t* inputSampleFloatPointer = &inputSampleFloat;
    FAL_Audio_Arch *audioArch = (FAL_Audio_Arch *) audioArchitecturePointer;
    FAL_Circular_Buffer *circBuff = audioArch->circularBuffer;
    audio_Limiter_Process(audioArch);
    find_Circular_Buffer_Pointers(circBuff);
    int16_t *in = inputSampleFloatPointer;
    int16_t intermediateBuffer = 0;
    int16_t output = 0;
    int16_t *outputPointer = &output;
    *(circBuff->readPointer) = *in;
    intermediateBuffer = *(circBuff->writePointer);
    *outputPointer = intermediateBuffer;
    //! Add error handling here...
    return *outputPointer;
}

void handleLimiterMemOutEnd
(
    void * arg
)
{
    //! TO DO: Decide if I want to pass limiter Arg... as an actual arg. Right now I am not and don't need to do these reasigns...
    limiterHandlerArg * limiterHandlerArgLocalBand1 = &limiterArg[0][0];
    limiterHandlerArg * limiterHandlerArgLocalBand2 = &limiterArg[0][1];
    limiterHandlerArg * limiterHandlerArgLocalBand3 = &limiterArg[0][2];
    limiterHandlerArg * limiterHandlerArgLocalBand4 = &limiterArg[0][3];
    limiterHandlerArg * limiterHandlerArgLocalBand5 = &limiterArg[0][4];
    limiterHandlerArg * limiterHandlerArgLocalBand6 = &limiterArg[0][5];
    limiterHandlerArg * limiterHandlerArgLocalBand7 = &limiterArg[0][6];

    graph_ctx* currentGraphLocal = limiterHandlerArgLocalBand1->currentGraphLocal;
    pi_sfu_mem_port_t* limiterMemOutPortLocal = limiterHandlerArgLocalBand1->limiterMemOutPortLocal;
    int port = limiterHandlerArgLocalBand1->portLocal;
    pi_sfu_buffer_t (*limiterMemOutSfuFcBuffersLocal)[LIMITER_NUM_BUF_IN_RING] = limiterHandlerArgLocalBand1->limiterMemOutSfuFcBuffersLocal;
    pi_sfu_buffer_t (*limiterMemInFcSfuBuffersLocal)[LIMITER_NUM_BUF_IN_RING] = limiterHandlerArgLocalBand1->limiterMemInFcSfuBuffersLocal;

    FAL_Audio_Arch *audioArchitecturePointerLocalBand1 = limiterHandlerArgLocalBand1->audioArchitecturePointerLocal;
    bool *memOutUartFlagPointerLocalBand1 = limiterHandlerArgLocalBand1->memOutUartFlagPointerLocal;
    FAL_Audio_Arch *audioArchitecturePointerLocalBand2 = limiterHandlerArgLocalBand2->audioArchitecturePointerLocal;
    bool *memOutUartFlagPointerLocalBand2 = limiterHandlerArgLocalBand2->memOutUartFlagPointerLocal;
    FAL_Audio_Arch *audioArchitecturePointerLocalBand3 = limiterHandlerArgLocalBand3->audioArchitecturePointerLocal;
    bool *memOutUartFlagPointerLocalBand3 = limiterHandlerArgLocalBand3->memOutUartFlagPointerLocal;
    FAL_Audio_Arch *audioArchitecturePointerLocalBand4 = limiterHandlerArgLocalBand4->audioArchitecturePointerLocal;
    bool *memOutUartFlagPointerLocalBand4 = limiterHandlerArgLocalBand4->memOutUartFlagPointerLocal;
    FAL_Audio_Arch *audioArchitecturePointerLocalBand5 = limiterHandlerArgLocalBand5->audioArchitecturePointerLocal;
    bool *memOutUartFlagPointerLocalBand5 = limiterHandlerArgLocalBand5->memOutUartFlagPointerLocal;
    FAL_Audio_Arch *audioArchitecturePointerLocalBand6 = limiterHandlerArgLocalBand6->audioArchitecturePointerLocal;
    bool *memOutUartFlagPointerLocalBand6 = limiterHandlerArgLocalBand6->memOutUartFlagPointerLocal;
    FAL_Audio_Arch *audioArchitecturePointerLocalBand7 = limiterHandlerArgLocalBand7->audioArchitecturePointerLocal;
    bool *memOutUartFlagPointerLocalBand7 = limiterHandlerArgLocalBand7->memOutUartFlagPointerLocal;

    int32_t intermediary6kOutputMixer;
    int32_t intermediary3kOutputMixer;
    int32_t intermediary1_5kOutputMixer;
    int32_t intermediary750OutputMixer;
    int32_t intermediary375OutputMixer;
    int32_t intermediary187_5OutputMixer;
    int32_t intermediary93_75OutputMixer;

    int32_t inputSampleInt32 = *((int32_t*)limiterMemOutSfuFcBuffersLocal[port][0].data);
    int16_t inputSampleInt16 = (int16_t)(inputSampleInt32 >> 13); // Drop least-significant 8 bits

    // ====== stage1FilterSpliter ======
    *stage1SubStage1HaFilter[0].currentBiquadSamplePointer = inputSampleInt16;
    *stage1SubStage1HbFilter[0].currentBiquadSamplePointer = inputSampleInt16;
        // ====== stage1SubStage1HaFilter ======
        biquadFilterCallback(stage1SubStage1HaFilter, 0);
        *stage1SubStage1HaFilter[1].currentBiquadSamplePointer = *stage1SubStage1HaFilter[0].filteredBiquadSamplePointer;
        biquadFilterCallback(stage1SubStage1HaFilter, 1);
        // ====== stage1SubStage1HbFilter ======
        biquadFilterCallback(stage1SubStage1HbFilter, 0);
        *stage1SubStage1HbFilter[1].currentBiquadSamplePointer = *stage1SubStage1HbFilter[0].filteredBiquadSamplePointer;
        biquadFilterCallback(stage1SubStage1HbFilter, 1);
        int32_t haIntermediate = (int32_t) *stage1SubStage1HaFilter[1].filteredBiquadSamplePointer;
        int32_t hbIntermediate = (int32_t) *stage1SubStage1HbFilter[1].filteredBiquadSamplePointer;
            // ====== stage1SubStage1GhpMixer ======    
            int32_t stage1SubStage1GhpMixer = 0;
            stage1SubStage1GhpMixer = band7Enable * (haIntermediate - hbIntermediate) >> 1;;
            #ifdef ENABLE_LIMITER_BAND_7
            stage1SubStage1GhpMixer = audio_Limiter_Callback(stage1SubStage1GhpMixer,
                audioArchitecturePointerLocalBand7,
                port,
                memOutUartFlagPointerLocalBand7
            );
            #endif
            // ====== stage1SubStage1GlpMixer ======    
            int32_t stage1SubStage1GlpMixer = 0;
            stage1SubStage1GlpMixer = (haIntermediate + hbIntermediate) >> 1;;
                // ====== resampler12To6kHz ======    
                if (resampler12To6kHzCount == 0)
                {
                    resampler12To6kHzCount = 1;
                    // ====== stage2FilterSpliter ======
                    *stage2SubStage1HaFilter[0].currentBiquadSamplePointer = (int16_t) stage1SubStage1GlpMixer;
                    *stage2SubStage1HbFilter[0].currentBiquadSamplePointer = (int16_t) stage1SubStage1GlpMixer;
                        // ====== stage2SubStage1HaFilter ======
                        biquadFilterCallback(stage2SubStage1HaFilter, 0);
                        *stage2SubStage1HaFilter[1].currentBiquadSamplePointer = *stage2SubStage1HaFilter[0].filteredBiquadSamplePointer;
                        biquadFilterCallback(stage2SubStage1HaFilter, 1);
                        // ====== stage2SubStage1HbFilter ======
                        biquadFilterCallback(stage2SubStage1HbFilter, 0);
                        *stage2SubStage1HbFilter[1].currentBiquadSamplePointer = *stage2SubStage1HbFilter[0].filteredBiquadSamplePointer;
                        biquadFilterCallback(stage2SubStage1HbFilter, 1);
                        int32_t haIntermediate = (int32_t) *stage2SubStage1HaFilter[1].filteredBiquadSamplePointer;
                        int32_t hbIntermediate = (int32_t) *stage2SubStage1HbFilter[1].filteredBiquadSamplePointer;
                            // ====== stage2SubStage1GhpMixer ======    
                            int32_t stage2SubStage1GhpMixer = 0;
                            stage2SubStage1GhpMixer = band6Enable * (haIntermediate - hbIntermediate) >> 1;;
                            #ifdef ENABLE_LIMITER_BAND_6
                            stage2SubStage1GhpMixer = audio_Limiter_Callback(stage2SubStage1GhpMixer,
                                audioArchitecturePointerLocalBand6,
                                port,
                                memOutUartFlagPointerLocalBand6
                            );
                            #endif
                            // ====== stage2SubStage1GlpMixer ======    
                            int32_t stage2SubStage1GlpMixer = 0;
                            stage2SubStage1GlpMixer = (haIntermediate + hbIntermediate) >> 1;;
                                // ====== resampler6To3kHz ======    
                                if (resampler6To3kHzCount == 0)
                                {
                                    resampler6To3kHzCount = 1;
                                    // ====== stage3FilterSpliter ======
                                    *stage3SubStage1HaFilter[0].currentBiquadSamplePointer = (int16_t) stage2SubStage1GlpMixer;
                                    *stage3SubStage1HbFilter[0].currentBiquadSamplePointer = (int16_t) stage2SubStage1GlpMixer;
                                        // ====== stage3SubStage1HaFilter ======
                                        biquadFilterCallback(stage3SubStage1HaFilter, 0);
                                        *stage3SubStage1HaFilter[1].currentBiquadSamplePointer = *stage3SubStage1HaFilter[0].filteredBiquadSamplePointer;
                                        biquadFilterCallback(stage3SubStage1HaFilter, 1);
                                        // ====== stage3SubStage1HbFilter ======
                                        biquadFilterCallback(stage3SubStage1HbFilter, 0);
                                        *stage3SubStage1HbFilter[1].currentBiquadSamplePointer = *stage3SubStage1HbFilter[0].filteredBiquadSamplePointer;
                                        biquadFilterCallback(stage3SubStage1HbFilter, 1);
                                        int32_t haIntermediate = (int32_t) *stage3SubStage1HaFilter[1].filteredBiquadSamplePointer;
                                        int32_t hbIntermediate = (int32_t) *stage3SubStage1HbFilter[1].filteredBiquadSamplePointer;
                                            // ====== stage3SubStage1GhpMixer ======    
                                            int32_t stage3SubStage1GhpMixer = 0;
                                            stage3SubStage1GhpMixer = band5Enable * (haIntermediate - hbIntermediate) >> 1;;
                                            #ifdef ENABLE_LIMITER_BAND_5
                                            stage3SubStage1GhpMixer = audio_Limiter_Callback(stage3SubStage1GhpMixer,
                                                audioArchitecturePointerLocalBand5,
                                                port,
                                                memOutUartFlagPointerLocalBand5
                                            );
                                            #endif
                                            // ====== stage3SubStage1GlpMixer ======    
                                            int32_t stage3SubStage1GlpMixer = 0;
                                            stage3SubStage1GlpMixer = (haIntermediate + hbIntermediate) >> 1;;
                                                // ====== resampler3To1_5kHz ======    
                                                if (resampler3To1_5kHzCount == 0)
                                                {
                                                    resampler3To1_5kHzCount = 1;
                                                    // ====== stage4FilterSpliter ======
                                                    *stage4SubStage1HaFilter[0].currentBiquadSamplePointer = (int16_t) stage3SubStage1GlpMixer;
                                                    *stage4SubStage1HbFilter[0].currentBiquadSamplePointer = (int16_t) stage3SubStage1GlpMixer;
                                                        // ====== stage4SubStage1HaFilter ======
                                                        biquadFilterCallback(stage4SubStage1HaFilter, 0);
                                                        *stage4SubStage1HaFilter[1].currentBiquadSamplePointer = *stage4SubStage1HaFilter[0].filteredBiquadSamplePointer;
                                                        biquadFilterCallback(stage4SubStage1HaFilter, 1);
                                                        // ====== stage4SubStage1HbFilter ======
                                                        biquadFilterCallback(stage4SubStage1HbFilter, 0);
                                                        *stage4SubStage1HbFilter[1].currentBiquadSamplePointer = *stage4SubStage1HbFilter[0].filteredBiquadSamplePointer;
                                                        biquadFilterCallback(stage4SubStage1HbFilter, 1);
                                                        int32_t haIntermediate = (int32_t) *stage4SubStage1HaFilter[1].filteredBiquadSamplePointer;
                                                        int32_t hbIntermediate = (int32_t) *stage4SubStage1HbFilter[1].filteredBiquadSamplePointer;
                                                            // ====== stage4SubStage1GhpMixer ======    
                                                            int32_t stage4SubStage1GhpMixer = 0;
                                                            stage4SubStage1GhpMixer = band4Enable * (haIntermediate - hbIntermediate) >> 1;;
                                                            #ifdef ENABLE_LIMITER_BAND_4
                                                            stage4SubStage1GhpMixer = audio_Limiter_Callback(stage4SubStage1GhpMixer,
                                                                audioArchitecturePointerLocalBand4,
                                                                port,
                                                                memOutUartFlagPointerLocalBand4
                                                            );
                                                            #endif
                                                            // ====== stage4SubStage1GlpMixer ======    
                                                            int32_t stage4SubStage1GlpMixer = 0;
                                                            stage4SubStage1GlpMixer = (haIntermediate + hbIntermediate) >> 1;;
                                                                // ====== resampler1_5To750Hz ======    
                                                                if (resampler1_5To750HzCount == 0)
                                                                {
                                                                    resampler1_5To750HzCount = 1;
                                                                    // ====== stage5FilterSpliter ======
                                                                    *stage5SubStage1HaFilter[0].currentBiquadSamplePointer = (int16_t) stage4SubStage1GlpMixer;
                                                                    *stage5SubStage1HbFilter[0].currentBiquadSamplePointer = (int16_t) stage4SubStage1GlpMixer;
                                                                        // ====== stage5SubStage1HaFilter ======
                                                                        biquadFilterCallback(stage5SubStage1HaFilter, 0);
                                                                        *stage5SubStage1HaFilter[1].currentBiquadSamplePointer = *stage5SubStage1HaFilter[0].filteredBiquadSamplePointer;
                                                                        biquadFilterCallback(stage5SubStage1HaFilter, 1);
                                                                        // ====== stage5SubStage1HbFilter ======
                                                                        biquadFilterCallback(stage5SubStage1HbFilter, 0);
                                                                        *stage5SubStage1HbFilter[1].currentBiquadSamplePointer = *stage5SubStage1HbFilter[0].filteredBiquadSamplePointer;
                                                                        biquadFilterCallback(stage5SubStage1HbFilter, 1);
                                                                        int32_t haIntermediate = (int32_t) *stage5SubStage1HaFilter[1].filteredBiquadSamplePointer;
                                                                        int32_t hbIntermediate = (int32_t) *stage5SubStage1HbFilter[1].filteredBiquadSamplePointer;
                                                                            // ====== stage5SubStage1GhpMixer ======    
                                                                            int32_t stage5SubStage1GhpMixer = 0;
                                                                            stage5SubStage1GhpMixer = band3Enable * (haIntermediate - hbIntermediate) >> 1;;
                                                                            #ifdef ENABLE_LIMITER_BAND_3
                                                                            stage5SubStage1GhpMixer = audio_Limiter_Callback(stage5SubStage1GhpMixer,
                                                                                audioArchitecturePointerLocalBand3,
                                                                                port,
                                                                                memOutUartFlagPointerLocalBand3
                                                                            );
                                                                            #endif
                                                                            // ====== stage5SubStage1GlpMixer ======    
                                                                            int32_t stage5SubStage1GlpMixer = 0;
                                                                            stage5SubStage1GlpMixer = (haIntermediate + hbIntermediate) >> 1;
                                                                                // ====== resampler750To375Hz ======    
                                                                                if (resampler750To375HzCount == 0)
                                                                                {
                                                                                    resampler750To375HzCount = 1;
                                                                                    // ====== stage6FilterSpliter ======
                                                                                    *stage6SubStage1HaFilter[0].currentBiquadSamplePointer = (int16_t) stage5SubStage1GlpMixer;
                                                                                    *stage6SubStage1HbFilter[0].currentBiquadSamplePointer = (int16_t) stage5SubStage1GlpMixer;
                                                                                        // ====== stage6SubStage1HaFilter ======
                                                                                        biquadFilterCallback(stage6SubStage1HaFilter, 0);
                                                                                        *stage6SubStage1HaFilter[1].currentBiquadSamplePointer = *stage6SubStage1HaFilter[0].filteredBiquadSamplePointer;
                                                                                        biquadFilterCallback(stage6SubStage1HaFilter, 1);
                                                                                        // ====== stage6SubStage1HbFilter ======
                                                                                        biquadFilterCallback(stage6SubStage1HbFilter, 0);
                                                                                        *stage6SubStage1HbFilter[1].currentBiquadSamplePointer = *stage6SubStage1HbFilter[0].filteredBiquadSamplePointer;
                                                                                        biquadFilterCallback(stage6SubStage1HbFilter, 1);
                                                                                        int32_t haIntermediate = (int32_t) *stage6SubStage1HaFilter[1].filteredBiquadSamplePointer;
                                                                                        int32_t hbIntermediate = (int32_t) *stage6SubStage1HbFilter[1].filteredBiquadSamplePointer;
                                                                                            // ====== stage6SubStage1GhpMixer ======    
                                                                                            int32_t stage6SubStage1GhpMixer = 0;
                                                                                            stage6SubStage1GhpMixer = band2Enable * (haIntermediate - hbIntermediate) >> 1;;
                                                                                            #ifdef ENABLE_LIMITER_BAND_2
                                                                                            stage6SubStage1GhpMixer = audio_Limiter_Callback(stage6SubStage1GhpMixer,
                                                                                                audioArchitecturePointerLocalBand2,
                                                                                                port,
                                                                                                memOutUartFlagPointerLocalBand2
                                                                                            );
                                                                                            #endif
                                                                                            // ====== stage6SubStage1GlpMixer ======    
                                                                                            int32_t stage6SubStage1GlpMixer = 0;
                                                                                            stage6SubStage1GlpMixer = band1Enable * (haIntermediate + hbIntermediate) >> 1;
                                                                                            #ifdef ENABLE_LIMITER_BAND_1
                                                                                            stage6SubStage1GlpMixer = audio_Limiter_Callback(stage6SubStage1GlpMixer,
                                                                                                audioArchitecturePointerLocalBand1,
                                                                                                port,
                                                                                                memOutUartFlagPointerLocalBand1
                                                                                            );
                                                                                            #endif                                                                                           
                                                                                            intermediary375OutputMixer = stage6SubStage1GlpMixer + stage6SubStage1GhpMixer;
                                                                                } else
                                                                                {
                                                                                    resampler750To375HzCount--;
                                                                                    intermediary375OutputMixer = 0;
                                                                                }
                                                                                    // ====== stage6SubStage1UpHaFilterSpliter ======
                                                                                    *stage6SubStage1UpHaFilter[0].currentBiquadSamplePointer = (int16_t) intermediary375OutputMixer;
                                                                                    *stage6SubStage1UpHbFilter[0].currentBiquadSamplePointer = (int16_t) intermediary375OutputMixer;
                                                                                        // ====== stage6SubStage1UpHaFilter ======
                                                                                        biquadFilterCallback(stage6SubStage1UpHaFilter, 0);
                                                                                        *stage6SubStage1UpHaFilter[1].currentBiquadSamplePointer = *stage6SubStage1UpHaFilter[0].filteredBiquadSamplePointer;
                                                                                        biquadFilterCallback(stage6SubStage1UpHaFilter, 1);
                                                                                        // ====== stage6SubStage1UpHbFilter ======
                                                                                        biquadFilterCallback(stage6SubStage1UpHbFilter, 0);
                                                                                        *stage6SubStage1UpHbFilter[1].currentBiquadSamplePointer = *stage6SubStage1UpHbFilter[0].filteredBiquadSamplePointer;
                                                                                        biquadFilterCallback(stage6SubStage1UpHbFilter, 1);
                                                                                            // ====== stage6SubStage1UpGlpMixer ======   
                                                                                            intermediary375OutputMixer = *stage6SubStage1UpHaFilter[1].filteredBiquadSamplePointer + *stage6SubStage1UpHbFilter[1].filteredBiquadSamplePointer;
                                                                                            intermediary750OutputMixer = stage5SubStage1GhpMixer + intermediary375OutputMixer;
                                                                } else
                                                                {
                                                                    resampler1_5To750HzCount--;
                                                                    intermediary750OutputMixer = 0;
                                                                }
                                                                    // ====== stage5SubStage1UpHaFilterSpliter ======
                                                                    *stage5SubStage1UpHaFilter[0].currentBiquadSamplePointer = (int16_t) intermediary750OutputMixer;
                                                                    *stage5SubStage1UpHbFilter[0].currentBiquadSamplePointer = (int16_t) intermediary750OutputMixer;
                                                                        // ====== stage5SubStage1UpHaFilter ======
                                                                        biquadFilterCallback(stage5SubStage1UpHaFilter, 0);
                                                                        *stage5SubStage1UpHaFilter[1].currentBiquadSamplePointer = *stage5SubStage1UpHaFilter[0].filteredBiquadSamplePointer;
                                                                        biquadFilterCallback(stage5SubStage1UpHaFilter, 1);
                                                                        // ====== stage5SubStage1UpHbFilter ======
                                                                        biquadFilterCallback(stage5SubStage1UpHbFilter, 0);
                                                                        *stage5SubStage1UpHbFilter[1].currentBiquadSamplePointer = *stage5SubStage1UpHbFilter[0].filteredBiquadSamplePointer;
                                                                        biquadFilterCallback(stage5SubStage1UpHbFilter, 1);
                                                                            // ====== stage5SubStage1UpGlpMixer ======   
                                                                            intermediary750OutputMixer = *stage5SubStage1UpHaFilter[1].filteredBiquadSamplePointer + *stage5SubStage1UpHbFilter[1].filteredBiquadSamplePointer;
                                                                            intermediary1_5kOutputMixer = stage4SubStage1GhpMixer + intermediary750OutputMixer;
                                                } else
                                                {
                                                    resampler3To1_5kHzCount--;
                                                    intermediary1_5kOutputMixer = 0;
                                                }
                                                    // ====== stage4SubStage1UpHaFilterSpliter ======
                                                    *stage4SubStage1UpHaFilter[0].currentBiquadSamplePointer = (int16_t) intermediary1_5kOutputMixer;
                                                    *stage4SubStage1UpHbFilter[0].currentBiquadSamplePointer = (int16_t) intermediary1_5kOutputMixer;
                                                        // ====== stage4SubStage1UpHaFilter ======
                                                        biquadFilterCallback(stage4SubStage1UpHaFilter, 0);
                                                        *stage4SubStage1UpHaFilter[1].currentBiquadSamplePointer = *stage4SubStage1UpHaFilter[0].filteredBiquadSamplePointer;
                                                        biquadFilterCallback(stage4SubStage1UpHaFilter, 1);
                                                        // ====== stage4SubStage1UpHbFilter ======
                                                        biquadFilterCallback(stage4SubStage1UpHbFilter, 0);
                                                        *stage4SubStage1UpHbFilter[1].currentBiquadSamplePointer = *stage4SubStage1UpHbFilter[0].filteredBiquadSamplePointer;
                                                        biquadFilterCallback(stage4SubStage1UpHbFilter, 1);
                                                            // ====== stage4SubStage1UpGlpMixer ======   
                                                            intermediary1_5kOutputMixer = *stage4SubStage1UpHaFilter[1].filteredBiquadSamplePointer + *stage4SubStage1UpHbFilter[1].filteredBiquadSamplePointer;
                                                            intermediary3kOutputMixer = stage3SubStage1GhpMixer + intermediary1_5kOutputMixer;
                                } else
                                {
                                    resampler6To3kHzCount--;
                                    intermediary3kOutputMixer = 0;
                                }
                                    // ====== stage3SubStage1UpHaFilterSpliter ======
                                    *stage3SubStage1UpHaFilter[0].currentBiquadSamplePointer = (int16_t) intermediary3kOutputMixer;
                                    *stage3SubStage1UpHbFilter[0].currentBiquadSamplePointer = (int16_t) intermediary3kOutputMixer;
                                        // ====== stage3SubStage1UpHaFilter ======
                                        biquadFilterCallback(stage3SubStage1UpHaFilter, 0);
                                        *stage3SubStage1UpHaFilter[1].currentBiquadSamplePointer = *stage3SubStage1UpHaFilter[0].filteredBiquadSamplePointer;
                                        biquadFilterCallback(stage3SubStage1UpHaFilter, 1);
                                        // ====== stage3SubStage1UpHbFilter ======
                                        biquadFilterCallback(stage3SubStage1UpHbFilter, 0);
                                        *stage3SubStage1UpHbFilter[1].currentBiquadSamplePointer = *stage3SubStage1UpHbFilter[0].filteredBiquadSamplePointer;
                                        biquadFilterCallback(stage3SubStage1UpHbFilter, 1);
                                            // ====== stage3SubStage1UpGlpMixer ======   
                                            intermediary3kOutputMixer = *stage3SubStage1UpHaFilter[1].filteredBiquadSamplePointer + *stage3SubStage1UpHbFilter[1].filteredBiquadSamplePointer;
                                            intermediary6kOutputMixer = stage2SubStage1GhpMixer + intermediary3kOutputMixer;
                } else
                {
                    resampler12To6kHzCount--;
                    intermediary6kOutputMixer = 0;
                }
                    // ====== stage2SubStage1UpHaFilterSpliter ======
                    *stage2SubStage1UpHaFilter[0].currentBiquadSamplePointer = (int16_t) intermediary6kOutputMixer;
                    *stage2SubStage1UpHbFilter[0].currentBiquadSamplePointer = (int16_t) intermediary6kOutputMixer;
                        // ====== stage2SubStage1UpHaFilter ======
                        biquadFilterCallback(stage2SubStage1UpHaFilter, 0);
                        *stage2SubStage1UpHaFilter[1].currentBiquadSamplePointer = *stage2SubStage1UpHaFilter[0].filteredBiquadSamplePointer;
                        biquadFilterCallback(stage2SubStage1UpHaFilter, 1);
                        // ====== stage2SubStage1UpHbFilter ======
                        biquadFilterCallback(stage2SubStage1UpHbFilter, 0);
                        *stage2SubStage1UpHbFilter[1].currentBiquadSamplePointer = *stage2SubStage1UpHbFilter[0].filteredBiquadSamplePointer;
                        biquadFilterCallback(stage2SubStage1UpHbFilter, 1);
                            // ====== stage2SubStage1UpGlpMixer ======   
                            intermediary6kOutputMixer = *stage2SubStage1UpHaFilter[1].filteredBiquadSamplePointer + *stage2SubStage1UpHbFilter[1].filteredBiquadSamplePointer;
            int32_t outputMixerInt32Mixer = 0;
            outputMixerInt32Mixer = (intermediary6kOutputMixer + stage1SubStage1GhpMixer) << 13;
    *((int32_t*)limiterMemInFcSfuBuffersLocal[port][0].data) = outputMixerInt32Mixer;
    pi_sfu_enqueue(currentGraphLocal->graph, limiterMemOutPortLocal, &limiterMemOutSfuFcBuffersLocal[port][0]); 
}

void audioArchPreformanceBenchmarkCounter
(
)
{
    #ifdef CYCLE_COUNTER_ENABLE
        if (cycleCounter == 48E3 * CYCLE_COUNTER_LENGTH_SECS)
        {
            // LOG_PRINT("Hello\n");
            preformanceTraceFlag = 1;
            cycleCounter = 0;
        } else
        {
            preformanceTraceFlag = 0;
            cycleCounter++;
        }
    #endif
}

//! TO DO: the biquad structs here should be general...
inline void biquadFilterCallback
(
    FAL_Biquad_Cascade *stage1SubStage1HaFilterLocal,
    int stage
)
{
    biquad_filt_circ_buff_typed(stage1SubStage1HaFilterLocal[stage].biquadBCoeff, stage1SubStage1HaFilterLocal[stage].biquadACoeff, *stage1SubStage1HaFilterLocal[stage].currentBiquadSamplePointer, stage1SubStage1HaFilterLocal[stage].inputDL, stage1SubStage1HaFilterLocal[stage].outputDL, stage1SubStage1HaFilterLocal[stage].inputDLPointer, stage1SubStage1HaFilterLocal[stage].outputDLPointer);
    *stage1SubStage1HaFilterLocal[stage].filteredBiquadSamplePointer = stage1SubStage1HaFilterLocal[stage].outputDL[*stage1SubStage1HaFilterLocal[stage].outputDLPointer - 1];
}

void handleLimiterMemInEnd
(
    void * arg
)
{
    limiterHandlerArg * limiterHandlerArgLocalBand1 = (limiterHandlerArg *) arg;
    int port = limiterHandlerArgLocalBand1->portLocal;
    graph_ctx* currentGraphLocal = limiterHandlerArgLocalBand1->currentGraphLocal;
    pi_sfu_buffer_t (*limiterMemInFcSfuBuffersLocal)[LIMITER_NUM_BUF_IN_RING] = limiterHandlerArgLocalBand1->limiterMemInFcSfuBuffersLocal;
    pi_sfu_mem_port_t* limiterMemInPortLocal = limiterHandlerArgLocalBand1->limiterMemInPortLocal;
    pi_sfu_enqueue(currentGraphLocal->graph, limiterMemInPortLocal, &limiterMemInFcSfuBuffersLocal[port][0]);
}

void init_limiter_buffers
(
    pi_sfu_buffer_t (*limiterMemOutSfuFcBuffersLocal)[LIMITER_NUM_BUF_IN_RING],
    pi_sfu_buffer_t (*limiterMemInSfuFcBuffersLocal)[LIMITER_NUM_BUF_IN_RING],
    pi_evt_t *limiterMemOutSfuFcTaskLocal,
    pi_evt_t *limiterMemInSfuFcTaskLocal,
    limiterHandlerArg **limiterArgPointerLocal
)
{
    for (int index = 0; index < LIMITER_NUM_BUF_IN_RING; index++){
        // MEM_OUT
        for (uint32_t port = 0; port < LIMITER_NUM_MEMOUT_BUFFERS; port++)
        {
            void *limiterBufferData = pi_l2_malloc(LIMITER_MEMOUT_BUFF_SIZE * LIMITER_BUFF_SAMPLE_SIZE);
            if(limiterBufferData == NULL){
                LOG_PRINT("Error Allocating Limiter Mem outputPointer Buffer\n");
            }
            pi_sfu_buffer_init(&limiterMemOutSfuFcBuffersLocal[port][index], limiterBufferData, LIMITER_MEMOUT_BUFF_SIZE, LIMITER_BUFF_SAMPLE_SIZE);
        }
        for (uint32_t port = 0; port < LIMITER_NUM_MEMOUT_BUFFERS; port++)
        {
            pi_evt_callback_irq_init(&limiterMemOutSfuFcTaskLocal[port], handleLimiterMemOutEnd,  (void *)limiterArgPointerLocal[port]);
            limiterMemOutSfuFcBuffersLocal[port][index].task = &limiterMemOutSfuFcTaskLocal[port];
            
        }
        // MEM_IN
        for (uint32_t port = 0; port < LIMITER_NUM_MEMOUT_BUFFERS; port++)
        {
            void *limiterBufferData = pi_l2_malloc(LIMITER_MEMIN_BUFF_SIZE * LIMITER_BUFF_SAMPLE_SIZE);
            if(limiterBufferData == NULL){
                LOG_PRINT("Error Allocating Limiter Mem In Buffer\n");
            }
            pi_sfu_buffer_init(&limiterMemInSfuFcBuffersLocal[port][index], limiterBufferData, LIMITER_MEMIN_BUFF_SIZE, LIMITER_BUFF_SAMPLE_SIZE);
        }
        for (uint32_t port = 0; port < LIMITER_NUM_MEMOUT_BUFFERS; port++)
        {
            pi_evt_callback_irq_init(&limiterMemInSfuFcTaskLocal[port], handleLimiterMemInEnd, (void *)limiterArgPointerLocal[port]);
            limiterMemInSfuFcBuffersLocal[port][index].task = &limiterMemInSfuFcTaskLocal[port];
            
        }
    };
}

void enqueue_limiter_mem_out_transfers
(
    pi_sfu_mem_port_t **limiterMemOutPortLocal, 
    graph_ctx* currentGraphLocal, 
    pi_sfu_buffer_t (*limiterMemOutSfuFcBuffersLocal)[LIMITER_NUM_BUF_IN_RING]
)
{
    /* Enqueue first uDMA transfers for MEM_OUT -> L2 */
    for (uint32_t port = 0; port < LIMITER_NUM_MEMOUT_BUFFERS; port++)
    {
        for (int index = 0; index < LIMITER_NUM_BUF_IN_RING; index++){

            pi_sfu_enqueue(currentGraphLocal->graph, limiterMemOutPortLocal[port], &limiterMemOutSfuFcBuffersLocal[port][index]);
        }
    }
}

void enqueue_limiter_mem_in_transfers
(
    pi_sfu_mem_port_t **limiterMemInPortLocal, 
    graph_ctx* currentGraphLocal, 
    pi_sfu_buffer_t (*limiterMemInFcSfuBuffersLocal)[LIMITER_NUM_BUF_IN_RING]
)
{
    /* Enqueue first uDMA transfers for MEM_OUT -> L2 */
    for (uint32_t port = 0; port < LIMITER_NUM_MEMOUT_BUFFERS; port++)
    {
        for (int index = 0; index < LIMITER_NUM_BUF_IN_RING; index++)
        {
            pi_sfu_enqueue(currentGraphLocal->graph, limiterMemInPortLocal[port], &limiterMemInFcSfuBuffersLocal[port][index]);
        }
    }
}

void bind_limiter_ports
(
    pi_sfu_mem_port_t **limiterMemOutPortLocal, 
    pi_sfu_mem_port_t **limiterMemInPortLocal,
    graph_ctx* currentGraphLocal,
    int graphIndex
)
{
    if (graphIndex == 0)
    {
        // limiterMemOutPortLocal[0] = pi_sfu_mem_port_get(currentGraphLocal->graph, SFU_Name(protectedTransparencyG, sfuFcMemoryOut));
        // limiterMemOutPortLocal[1] = pi_sfu_mem_port_get(currentGraphLocal->graph, SFU_Name(protectedTransparencyG, stage4SubStage4GhpMemoryOut));
        // limiterMemOutPortLocal[2] = pi_sfu_mem_port_get(currentGraphLocal->graph, SFU_Name(protectedTransparencyG, stage4SubStage3GhpMemoryOut));
        // limiterMemOutPortLocal[3] = pi_sfu_mem_port_get(currentGraphLocal->graph, SFU_Name(protectedTransparencyG, stage4SubStage2GhpMemoryOut));
        // limiterMemOutPortLocal[4] = pi_sfu_mem_port_get(currentGraphLocal->graph, SFU_Name(protectedTransparencyG, stage4SubStage1GhpMemoryOut));
        // limiterMemOutPortLocal[5] = pi_sfu_mem_port_get(currentGraphLocal->graph, SFU_Name(protectedTransparencyG, stage3SubStage1GhpMemoryOut));
    
        // limiterMemInPortLocal[0] = pi_sfu_mem_port_get(currentGraphLocal->graph, SFU_Name(protectedTransparencyG, fcSfuMemoryIn));
        // limiterMemInPortLocal[1] = pi_sfu_mem_port_get(currentGraphLocal->graph, SFU_Name(protectedTransparencyG, stage4SubStage4GhpMemoryIn));
        // limiterMemInPortLocal[2] = pi_sfu_mem_port_get(currentGraphLocal->graph, SFU_Name(protectedTransparencyG, stage4SubStage3GhpMemoryIn));
        // limiterMemInPortLocal[3] = pi_sfu_mem_port_get(currentGraphLocal->graph, SFU_Name(protectedTransparencyG, stage4SubStage2GhpMemoryIn));
        // limiterMemInPortLocal[4] = pi_sfu_mem_port_get(currentGraphLocal->graph, SFU_Name(protectedTransparencyG, stage4SubStage1GhpMemoryIn));
        // limiterMemInPortLocal[5] = pi_sfu_mem_port_get(currentGraphLocal->graph, SFU_Name(protectedTransparencyG, stage3SubStage1GhpMemoryIn));
    } else if (graphIndex == 1)
    {
        // limiterMemOutPortLocal[0] = pi_sfu_mem_port_get(currentGraphLocal->graph, SFU_Name(enhancedTransparency2, stage4SubStage4GlpMemoryOut));
        // limiterMemOutPortLocal[1] = pi_sfu_mem_port_get(currentGraphLocal->graph, SFU_Name(enhancedTransparency2, stage4SubStage4GhpMemoryOut));
        // limiterMemOutPortLocal[2] = pi_sfu_mem_port_get(currentGraphLocal->graph, SFU_Name(enhancedTransparency2, stage4SubStage3GhpMemoryOut));
        // limiterMemOutPortLocal[3] = pi_sfu_mem_port_get(currentGraphLocal->graph, SFU_Name(enhancedTransparency2, stage4SubStage2GhpMemoryOut));
        // limiterMemOutPortLocal[4] = pi_sfu_mem_port_get(currentGraphLocal->graph, SFU_Name(enhancedTransparency2, stage4SubStage1GhpMemoryOut));
        // limiterMemOutPortLocal[5] = pi_sfu_mem_port_get(currentGraphLocal->graph, SFU_Name(enhancedTransparency2, stage3SubStage1GhpMemoryOut));
    
        // limiterMemInPortLocal[0] = pi_sfu_mem_port_get(currentGraphLocal->graph, SFU_Name(enhancedTransparency2, stage4SubStage4GlpMemoryIn));
        // limiterMemInPortLocal[1] = pi_sfu_mem_port_get(currentGraphLocal->graph, SFU_Name(enhancedTransparency2, stage4SubStage4GhpMemoryIn));
        // limiterMemInPortLocal[2] = pi_sfu_mem_port_get(currentGraphLocal->graph, SFU_Name(enhancedTransparency2, stage4SubStage3GhpMemoryIn));
        // limiterMemInPortLocal[3] = pi_sfu_mem_port_get(currentGraphLocal->graph, SFU_Name(enhancedTransparency2, stage4SubStage2GhpMemoryIn));
        // limiterMemInPortLocal[4] = pi_sfu_mem_port_get(currentGraphLocal->graph, SFU_Name(enhancedTransparency2, stage4SubStage1GhpMemoryIn));
        // limiterMemInPortLocal[5] = pi_sfu_mem_port_get(currentGraphLocal->graph, SFU_Name(enhancedTransparency2, stage3SubStage1GhpMemoryIn));       
    }
}

void initLimiter
(
)
{
    for (int index2 = 0; index2 < 1; index2++)
    {
        for (int index = 0; index < LIMITER_NUM_MEMOUT_BUFFERS; index++)
        {
            sampleOutputBufferPointer[index2][index] = &sampleOutputBuffer[index2][index];
    
            /* Allocating and Constructing the Circular Buffer */
            circularBuffer[index2][index] = malloc(sizeof(FAL_Circular_Buffer));
            fal_Circular_Buffer_Construct(circularBuffer[index2][index], cBufferLength);
    
            /* Allocating and Constructing the FAL Audio Limiter */
            audioLimiter[index2][index] = malloc(sizeof(FAL_Audio_Limiter));
            fal_Audio_Limiter_Construct(audioLimiter[index2][index], peakValue, peakHoldLength, currentPeakValue);
    
            /* Allocating and Constructing the Audio Arch (Container for Circular Buffer and Limiter)*/
            audioArchitecturePointer[index2][index] = &audioArchitecture[index];
            // audioArchitecturePointer[index2][index] = malloc(sizeof(FAL_Audio_Arch));
            fal_Audio_Arch_Construct(audioArchitecturePointer[index2][index], circularBuffer[index2][index], audioLimiter[index2][index], index);
    
            limiterArgPointer[index2][index] = &limiterArg[index2][index];
            limiterArgPointer[index2][index]->portLocal = index;
            limiterArgPointer[index2][index]->limiterMemOutSfuFcBuffersLocal = limiterMemOutSfuFcBuffers[index2];
            limiterArgPointer[index2][index]->limiterMemInFcSfuBuffersLocal = limiterMemInFcSfuBuffers[index2];
            limiterArgPointer[index2][index]->audioArchitecturePointerLocal = audioArchitecturePointer[index2][index];
            limiterArgPointer[index2][index]->memOutUartFlagPointerLocal = memOutUartFlagPointer;
            //! TO DO: This should almost certainly be for current graph... not just graph0... need to adjust
            limiterArgPointer[index2][index]->currentGraphLocal = getGraphCtx(1);
        }
    }    
}

void initMultiRateMixers
(
)
{
    intermediaryOutputMixer = 0;
    intermediaryOutputMixerPointer = &intermediaryOutputMixer;
}

void initBiquadstage2SubStage1UpHaFilter
(
)
{
    for (int index = 0; index < NUM_BIQUAD_STAGES_STAGE1_SUBSTAGE1_HA_FILTER; index++)
    {
        stage2SubStage1UpHaFilter[index].currentBiquadSample = 0;
        stage2SubStage1UpHaFilter[index].currentBiquadSamplePointer = &stage2SubStage1UpHaFilter[index].currentBiquadSample;
        stage2SubStage1UpHaFilter[index].filteredBiquadSample = 0;
        stage2SubStage1UpHaFilter[index].filteredBiquadSamplePointer = &stage2SubStage1UpHaFilter[index].filteredBiquadSample;
        stage2SubStage1UpHaFilter[index].inputDLPointerInitilizationValue = 0;
        stage2SubStage1UpHaFilter[index].inputDLPointer = &stage2SubStage1UpHaFilter[index].inputDLPointerInitilizationValue;
        stage2SubStage1UpHaFilter[index].outputDLPointerInitilizationValue = 0;
        stage2SubStage1UpHaFilter[index].outputDLPointer = &stage2SubStage1UpHaFilter[index].outputDLPointerInitilizationValue;
        memcpy(stage2SubStage1UpHaFilter[index].biquadBCoeff, b_stage1SubStage1Ha[index], sizeof(b_stage2SubStage1Ha[index]));
        memcpy(stage2SubStage1UpHaFilter[index].biquadACoeff, a_stage1SubStage1Ha[index], sizeof(a_stage2SubStage1Ha[index]));
    }
}

void initBiquadstage2SubStage1UpHbFilter
(
)
{
    for (int index = 0; index < NUM_BIQUAD_STAGES_STAGE1_SUBSTAGE1_HB_FILTER; index++)
    {
        stage2SubStage1UpHbFilter[index].currentBiquadSample = 0;
        stage2SubStage1UpHbFilter[index].currentBiquadSamplePointer = &stage2SubStage1UpHbFilter[index].currentBiquadSample;
        stage2SubStage1UpHbFilter[index].filteredBiquadSample = 0;
        stage2SubStage1UpHbFilter[index].filteredBiquadSamplePointer = &stage2SubStage1UpHbFilter[index].filteredBiquadSample;
        stage2SubStage1UpHbFilter[index].inputDLPointerInitilizationValue = 0;
        stage2SubStage1UpHbFilter[index].inputDLPointer = &stage2SubStage1UpHbFilter[index].inputDLPointerInitilizationValue;
        stage2SubStage1UpHbFilter[index].outputDLPointerInitilizationValue = 0;
        stage2SubStage1UpHbFilter[index].outputDLPointer = &stage2SubStage1UpHbFilter[index].outputDLPointerInitilizationValue;
        memcpy(stage2SubStage1UpHbFilter[index].biquadBCoeff, b_stage1SubStage1Hb[index], sizeof(b_stage2SubStage1Hb[index]));
        memcpy(stage2SubStage1UpHbFilter[index].biquadACoeff, a_stage1SubStage1Hb[index], sizeof(a_stage2SubStage1Hb[index]));
    }
}

void initBiquadstage3SubStage1UpHaFilter
(
)
{
    for (int index = 0; index < NUM_BIQUAD_STAGES_STAGE1_SUBSTAGE1_HA_FILTER; index++)
    {
        stage3SubStage1UpHaFilter[index].currentBiquadSample = 0;
        stage3SubStage1UpHaFilter[index].currentBiquadSamplePointer = &stage3SubStage1UpHaFilter[index].currentBiquadSample;
        stage3SubStage1UpHaFilter[index].filteredBiquadSample = 0;
        stage3SubStage1UpHaFilter[index].filteredBiquadSamplePointer = &stage3SubStage1UpHaFilter[index].filteredBiquadSample;
        stage3SubStage1UpHaFilter[index].inputDLPointerInitilizationValue = 0;
        stage3SubStage1UpHaFilter[index].inputDLPointer = &stage3SubStage1UpHaFilter[index].inputDLPointerInitilizationValue;
        stage3SubStage1UpHaFilter[index].outputDLPointerInitilizationValue = 0;
        stage3SubStage1UpHaFilter[index].outputDLPointer = &stage3SubStage1UpHaFilter[index].outputDLPointerInitilizationValue;
        memcpy(stage3SubStage1UpHaFilter[index].biquadBCoeff, b_stage1SubStage1Ha[index], sizeof(b_stage3SubStage1Ha[index]));
        memcpy(stage3SubStage1UpHaFilter[index].biquadACoeff, a_stage1SubStage1Ha[index], sizeof(a_stage3SubStage1Ha[index]));
    }
}

void initBiquadstage3SubStage1UpHbFilter
(
)
{
    for (int index = 0; index < NUM_BIQUAD_STAGES_STAGE1_SUBSTAGE1_HB_FILTER; index++)
    {
        stage3SubStage1UpHbFilter[index].currentBiquadSample = 0;
        stage3SubStage1UpHbFilter[index].currentBiquadSamplePointer = &stage3SubStage1UpHbFilter[index].currentBiquadSample;
        stage3SubStage1UpHbFilter[index].filteredBiquadSample = 0;
        stage3SubStage1UpHbFilter[index].filteredBiquadSamplePointer = &stage3SubStage1UpHbFilter[index].filteredBiquadSample;
        stage3SubStage1UpHbFilter[index].inputDLPointerInitilizationValue = 0;
        stage3SubStage1UpHbFilter[index].inputDLPointer = &stage3SubStage1UpHbFilter[index].inputDLPointerInitilizationValue;
        stage3SubStage1UpHbFilter[index].outputDLPointerInitilizationValue = 0;
        stage3SubStage1UpHbFilter[index].outputDLPointer = &stage3SubStage1UpHbFilter[index].outputDLPointerInitilizationValue;
        memcpy(stage3SubStage1UpHbFilter[index].biquadBCoeff, b_stage1SubStage1Hb[index], sizeof(b_stage3SubStage1Hb[index]));
        memcpy(stage3SubStage1UpHbFilter[index].biquadACoeff, a_stage1SubStage1Hb[index], sizeof(a_stage3SubStage1Hb[index]));
    }
}

void initBiquadstage4SubStage1UpHaFilter
(
)
{
    for (int index = 0; index < NUM_BIQUAD_STAGES_STAGE1_SUBSTAGE1_HA_FILTER; index++)
    {
        stage4SubStage1UpHaFilter[index].currentBiquadSample = 0;
        stage4SubStage1UpHaFilter[index].currentBiquadSamplePointer = &stage4SubStage1UpHaFilter[index].currentBiquadSample;
        stage4SubStage1UpHaFilter[index].filteredBiquadSample = 0;
        stage4SubStage1UpHaFilter[index].filteredBiquadSamplePointer = &stage4SubStage1UpHaFilter[index].filteredBiquadSample;
        stage4SubStage1UpHaFilter[index].inputDLPointerInitilizationValue = 0;
        stage4SubStage1UpHaFilter[index].inputDLPointer = &stage4SubStage1UpHaFilter[index].inputDLPointerInitilizationValue;
        stage4SubStage1UpHaFilter[index].outputDLPointerInitilizationValue = 0;
        stage4SubStage1UpHaFilter[index].outputDLPointer = &stage4SubStage1UpHaFilter[index].outputDLPointerInitilizationValue;
        memcpy(stage4SubStage1UpHaFilter[index].biquadBCoeff, b_stage1SubStage1Ha[index], sizeof(b_stage4SubStage1Ha[index]));
        memcpy(stage4SubStage1UpHaFilter[index].biquadACoeff, a_stage1SubStage1Ha[index], sizeof(a_stage4SubStage1Ha[index]));
    }
}

void initBiquadstage4SubStage1UpHbFilter
(
)
{
    for (int index = 0; index < NUM_BIQUAD_STAGES_STAGE1_SUBSTAGE1_HB_FILTER; index++)
    {
        stage4SubStage1UpHbFilter[index].currentBiquadSample = 0;
        stage4SubStage1UpHbFilter[index].currentBiquadSamplePointer = &stage4SubStage1UpHbFilter[index].currentBiquadSample;
        stage4SubStage1UpHbFilter[index].filteredBiquadSample = 0;
        stage4SubStage1UpHbFilter[index].filteredBiquadSamplePointer = &stage4SubStage1UpHbFilter[index].filteredBiquadSample;
        stage4SubStage1UpHbFilter[index].inputDLPointerInitilizationValue = 0;
        stage4SubStage1UpHbFilter[index].inputDLPointer = &stage4SubStage1UpHbFilter[index].inputDLPointerInitilizationValue;
        stage4SubStage1UpHbFilter[index].outputDLPointerInitilizationValue = 0;
        stage4SubStage1UpHbFilter[index].outputDLPointer = &stage4SubStage1UpHbFilter[index].outputDLPointerInitilizationValue;
        memcpy(stage4SubStage1UpHbFilter[index].biquadBCoeff, b_stage1SubStage1Hb[index], sizeof(b_stage4SubStage1Hb[index]));
        memcpy(stage4SubStage1UpHbFilter[index].biquadACoeff, a_stage1SubStage1Hb[index], sizeof(a_stage4SubStage1Hb[index]));
    }
}

void initBiquadstage5SubStage1UpHaFilter
(
)
{
    for (int index = 0; index < NUM_BIQUAD_STAGES_STAGE1_SUBSTAGE1_HA_FILTER; index++)
    {
        stage5SubStage1UpHaFilter[index].currentBiquadSample = 0;
        stage5SubStage1UpHaFilter[index].currentBiquadSamplePointer = &stage5SubStage1UpHaFilter[index].currentBiquadSample;
        stage5SubStage1UpHaFilter[index].filteredBiquadSample = 0;
        stage5SubStage1UpHaFilter[index].filteredBiquadSamplePointer = &stage5SubStage1UpHaFilter[index].filteredBiquadSample;
        stage5SubStage1UpHaFilter[index].inputDLPointerInitilizationValue = 0;
        stage5SubStage1UpHaFilter[index].inputDLPointer = &stage5SubStage1UpHaFilter[index].inputDLPointerInitilizationValue;
        stage5SubStage1UpHaFilter[index].outputDLPointerInitilizationValue = 0;
        stage5SubStage1UpHaFilter[index].outputDLPointer = &stage5SubStage1UpHaFilter[index].outputDLPointerInitilizationValue;
        memcpy(stage5SubStage1UpHaFilter[index].biquadBCoeff, b_stage1SubStage1Ha[index], sizeof(b_stage5SubStage1Ha[index]));
        memcpy(stage5SubStage1UpHaFilter[index].biquadACoeff, a_stage1SubStage1Ha[index], sizeof(a_stage5SubStage1Ha[index]));
    }
}

void initBiquadstage5SubStage1UpHbFilter
(
)
{
    for (int index = 0; index < NUM_BIQUAD_STAGES_STAGE1_SUBSTAGE1_HB_FILTER; index++)
    {
        stage5SubStage1UpHbFilter[index].currentBiquadSample = 0;
        stage5SubStage1UpHbFilter[index].currentBiquadSamplePointer = &stage5SubStage1UpHbFilter[index].currentBiquadSample;
        stage5SubStage1UpHbFilter[index].filteredBiquadSample = 0;
        stage5SubStage1UpHbFilter[index].filteredBiquadSamplePointer = &stage5SubStage1UpHbFilter[index].filteredBiquadSample;
        stage5SubStage1UpHbFilter[index].inputDLPointerInitilizationValue = 0;
        stage5SubStage1UpHbFilter[index].inputDLPointer = &stage5SubStage1UpHbFilter[index].inputDLPointerInitilizationValue;
        stage5SubStage1UpHbFilter[index].outputDLPointerInitilizationValue = 0;
        stage5SubStage1UpHbFilter[index].outputDLPointer = &stage5SubStage1UpHbFilter[index].outputDLPointerInitilizationValue;
        memcpy(stage5SubStage1UpHbFilter[index].biquadBCoeff, b_stage1SubStage1Hb[index], sizeof(b_stage5SubStage1Hb[index]));
        memcpy(stage5SubStage1UpHbFilter[index].biquadACoeff, a_stage1SubStage1Hb[index], sizeof(a_stage5SubStage1Hb[index]));
    }
}

void initBiquadstage6SubStage1UpHaFilter
(
)
{
    for (int index = 0; index < NUM_BIQUAD_STAGES_STAGE1_SUBSTAGE1_HA_FILTER; index++)
    {
        stage6SubStage1UpHaFilter[index].currentBiquadSample = 0;
        stage6SubStage1UpHaFilter[index].currentBiquadSamplePointer = &stage6SubStage1UpHaFilter[index].currentBiquadSample;
        stage6SubStage1UpHaFilter[index].filteredBiquadSample = 0;
        stage6SubStage1UpHaFilter[index].filteredBiquadSamplePointer = &stage6SubStage1UpHaFilter[index].filteredBiquadSample;
        stage6SubStage1UpHaFilter[index].inputDLPointerInitilizationValue = 0;
        stage6SubStage1UpHaFilter[index].inputDLPointer = &stage6SubStage1UpHaFilter[index].inputDLPointerInitilizationValue;
        stage6SubStage1UpHaFilter[index].outputDLPointerInitilizationValue = 0;
        stage6SubStage1UpHaFilter[index].outputDLPointer = &stage6SubStage1UpHaFilter[index].outputDLPointerInitilizationValue;
        memcpy(stage6SubStage1UpHaFilter[index].biquadBCoeff, b_stage1SubStage1Ha[index], sizeof(b_stage6SubStage1Ha[index]));
        memcpy(stage6SubStage1UpHaFilter[index].biquadACoeff, a_stage1SubStage1Ha[index], sizeof(a_stage6SubStage1Ha[index]));
    }
}

void initBiquadstage6SubStage1UpHbFilter
(
)
{
    for (int index = 0; index < NUM_BIQUAD_STAGES_STAGE1_SUBSTAGE1_HB_FILTER; index++)
    {
        stage6SubStage1UpHbFilter[index].currentBiquadSample = 0;
        stage6SubStage1UpHbFilter[index].currentBiquadSamplePointer = &stage6SubStage1UpHbFilter[index].currentBiquadSample;
        stage6SubStage1UpHbFilter[index].filteredBiquadSample = 0;
        stage6SubStage1UpHbFilter[index].filteredBiquadSamplePointer = &stage6SubStage1UpHbFilter[index].filteredBiquadSample;
        stage6SubStage1UpHbFilter[index].inputDLPointerInitilizationValue = 0;
        stage6SubStage1UpHbFilter[index].inputDLPointer = &stage6SubStage1UpHbFilter[index].inputDLPointerInitilizationValue;
        stage6SubStage1UpHbFilter[index].outputDLPointerInitilizationValue = 0;
        stage6SubStage1UpHbFilter[index].outputDLPointer = &stage6SubStage1UpHbFilter[index].outputDLPointerInitilizationValue;
        memcpy(stage6SubStage1UpHbFilter[index].biquadBCoeff, b_stage1SubStage1Hb[index], sizeof(b_stage6SubStage1Hb[index]));
        memcpy(stage6SubStage1UpHbFilter[index].biquadACoeff, a_stage1SubStage1Hb[index], sizeof(a_stage6SubStage1Hb[index]));
    }
}

void initBiquadstage7SubStage1UpHaFilter
(
)
{
    for (int index = 0; index < NUM_BIQUAD_STAGES_STAGE1_SUBSTAGE1_HA_FILTER; index++)
    {
        stage7SubStage1UpHaFilter[index].currentBiquadSample = 0;
        stage7SubStage1UpHaFilter[index].currentBiquadSamplePointer = &stage7SubStage1UpHaFilter[index].currentBiquadSample;
        stage7SubStage1UpHaFilter[index].filteredBiquadSample = 0;
        stage7SubStage1UpHaFilter[index].filteredBiquadSamplePointer = &stage7SubStage1UpHaFilter[index].filteredBiquadSample;
        stage7SubStage1UpHaFilter[index].inputDLPointerInitilizationValue = 0;
        stage7SubStage1UpHaFilter[index].inputDLPointer = &stage7SubStage1UpHaFilter[index].inputDLPointerInitilizationValue;
        stage7SubStage1UpHaFilter[index].outputDLPointerInitilizationValue = 0;
        stage7SubStage1UpHaFilter[index].outputDLPointer = &stage7SubStage1UpHaFilter[index].outputDLPointerInitilizationValue;
        memcpy(stage7SubStage1UpHaFilter[index].biquadBCoeff, b_stage1SubStage1Ha[index], sizeof(b_stage7SubStage1Ha[index]));
        memcpy(stage7SubStage1UpHaFilter[index].biquadACoeff, a_stage1SubStage1Ha[index], sizeof(a_stage7SubStage1Ha[index]));
    }
}

void initBiquadstage7SubStage1UpHbFilter
(
)
{
    for (int index = 0; index < NUM_BIQUAD_STAGES_STAGE1_SUBSTAGE1_HB_FILTER; index++)
    {
        stage7SubStage1UpHbFilter[index].currentBiquadSample = 0;
        stage7SubStage1UpHbFilter[index].currentBiquadSamplePointer = &stage7SubStage1UpHbFilter[index].currentBiquadSample;
        stage7SubStage1UpHbFilter[index].filteredBiquadSample = 0;
        stage7SubStage1UpHbFilter[index].filteredBiquadSamplePointer = &stage7SubStage1UpHbFilter[index].filteredBiquadSample;
        stage7SubStage1UpHbFilter[index].inputDLPointerInitilizationValue = 0;
        stage7SubStage1UpHbFilter[index].inputDLPointer = &stage7SubStage1UpHbFilter[index].inputDLPointerInitilizationValue;
        stage7SubStage1UpHbFilter[index].outputDLPointerInitilizationValue = 0;
        stage7SubStage1UpHbFilter[index].outputDLPointer = &stage7SubStage1UpHbFilter[index].outputDLPointerInitilizationValue;
        memcpy(stage7SubStage1UpHbFilter[index].biquadBCoeff, b_stage1SubStage1Hb[index], sizeof(b_stage7SubStage1Hb[index]));
        memcpy(stage7SubStage1UpHbFilter[index].biquadACoeff, a_stage1SubStage1Hb[index], sizeof(a_stage7SubStage1Hb[index]));
    }
}

void initBiquadstage8SubStage1UpHaFilter
(
)
{
    for (int index = 0; index < NUM_BIQUAD_STAGES_STAGE1_SUBSTAGE1_HA_FILTER; index++)
    {
        stage8SubStage1UpHaFilter[index].currentBiquadSample = 0;
        stage8SubStage1UpHaFilter[index].currentBiquadSamplePointer = &stage8SubStage1UpHaFilter[index].currentBiquadSample;
        stage8SubStage1UpHaFilter[index].filteredBiquadSample = 0;
        stage8SubStage1UpHaFilter[index].filteredBiquadSamplePointer = &stage8SubStage1UpHaFilter[index].filteredBiquadSample;
        stage8SubStage1UpHaFilter[index].inputDLPointerInitilizationValue = 0;
        stage8SubStage1UpHaFilter[index].inputDLPointer = &stage8SubStage1UpHaFilter[index].inputDLPointerInitilizationValue;
        stage8SubStage1UpHaFilter[index].outputDLPointerInitilizationValue = 0;
        stage8SubStage1UpHaFilter[index].outputDLPointer = &stage8SubStage1UpHaFilter[index].outputDLPointerInitilizationValue;
        memcpy(stage8SubStage1UpHaFilter[index].biquadBCoeff, b_stage1SubStage1Ha[index], sizeof(b_stage8SubStage1Ha[index]));
        memcpy(stage8SubStage1UpHaFilter[index].biquadACoeff, a_stage1SubStage1Ha[index], sizeof(a_stage8SubStage1Ha[index]));
    }
}

void initBiquadstage8SubStage1UpHbFilter
(
)
{
    for (int index = 0; index < NUM_BIQUAD_STAGES_STAGE1_SUBSTAGE1_HB_FILTER; index++)
    {
        stage8SubStage1UpHbFilter[index].currentBiquadSample = 0;
        stage8SubStage1UpHbFilter[index].currentBiquadSamplePointer = &stage8SubStage1UpHbFilter[index].currentBiquadSample;
        stage8SubStage1UpHbFilter[index].filteredBiquadSample = 0;
        stage8SubStage1UpHbFilter[index].filteredBiquadSamplePointer = &stage8SubStage1UpHbFilter[index].filteredBiquadSample;
        stage8SubStage1UpHbFilter[index].inputDLPointerInitilizationValue = 0;
        stage8SubStage1UpHbFilter[index].inputDLPointer = &stage8SubStage1UpHbFilter[index].inputDLPointerInitilizationValue;
        stage8SubStage1UpHbFilter[index].outputDLPointerInitilizationValue = 0;
        stage8SubStage1UpHbFilter[index].outputDLPointer = &stage8SubStage1UpHbFilter[index].outputDLPointerInitilizationValue;
        memcpy(stage8SubStage1UpHbFilter[index].biquadBCoeff, b_stage1SubStage1Hb[index], sizeof(b_stage8SubStage1Hb[index]));
        memcpy(stage8SubStage1UpHbFilter[index].biquadACoeff, a_stage1SubStage1Hb[index], sizeof(a_stage8SubStage1Hb[index]));
    }
}

void initBiquadstage1SubStage1HaFilter
(
)
{
    for (int index = 0; index < NUM_BIQUAD_STAGES_STAGE1_SUBSTAGE1_HA_FILTER; index++)
    {
        stage1SubStage1HaFilter[index].currentBiquadSample = 0;
        stage1SubStage1HaFilter[index].currentBiquadSamplePointer = &stage1SubStage1HaFilter[index].currentBiquadSample;
        stage1SubStage1HaFilter[index].filteredBiquadSample = 0;
        stage1SubStage1HaFilter[index].filteredBiquadSamplePointer = &stage1SubStage1HaFilter[index].filteredBiquadSample;
        stage1SubStage1HaFilter[index].inputDLPointerInitilizationValue = 0;
        stage1SubStage1HaFilter[index].inputDLPointer = &stage1SubStage1HaFilter[index].inputDLPointerInitilizationValue;
        stage1SubStage1HaFilter[index].outputDLPointerInitilizationValue = 0;
        stage1SubStage1HaFilter[index].outputDLPointer = &stage1SubStage1HaFilter[index].outputDLPointerInitilizationValue;
        memcpy(stage1SubStage1HaFilter[index].biquadBCoeff, b_stage1SubStage1Ha[index], sizeof(b_stage1SubStage1Ha[index]));
        memcpy(stage1SubStage1HaFilter[index].biquadACoeff, a_stage1SubStage1Ha[index], sizeof(a_stage1SubStage1Ha[index]));
    }
}

void initBiquadstage1SubStage1HbFilter
(
)
{
    for (int index = 0; index < NUM_BIQUAD_STAGES_STAGE1_SUBSTAGE1_HB_FILTER; index++)
    {
        stage1SubStage1HbFilter[index].currentBiquadSample = 0;
        stage1SubStage1HbFilter[index].currentBiquadSamplePointer = &stage1SubStage1HbFilter[index].currentBiquadSample;
        stage1SubStage1HbFilter[index].filteredBiquadSample = 0;
        stage1SubStage1HbFilter[index].filteredBiquadSamplePointer = &stage1SubStage1HbFilter[index].filteredBiquadSample;
        stage1SubStage1HbFilter[index].inputDLPointerInitilizationValue = 0;
        stage1SubStage1HbFilter[index].inputDLPointer = &stage1SubStage1HbFilter[index].inputDLPointerInitilizationValue;
        stage1SubStage1HbFilter[index].outputDLPointerInitilizationValue = 0;
        stage1SubStage1HbFilter[index].outputDLPointer = &stage1SubStage1HbFilter[index].outputDLPointerInitilizationValue;
        memcpy(stage1SubStage1HbFilter[index].biquadBCoeff, b_stage1SubStage1Hb[index], sizeof(b_stage1SubStage1Hb[index]));
        memcpy(stage1SubStage1HbFilter[index].biquadACoeff, a_stage1SubStage1Hb[index], sizeof(a_stage1SubStage1Hb[index]));
    }
}

void initBiquadstage2SubStage1HaFilter
(
)
{
    for (int index = 0; index < NUM_BIQUAD_STAGES_STAGE1_SUBSTAGE1_HA_FILTER; index++)
    {
        stage2SubStage1HaFilter[index].currentBiquadSample = 0;
        stage2SubStage1HaFilter[index].currentBiquadSamplePointer = &stage2SubStage1HaFilter[index].currentBiquadSample;
        stage2SubStage1HaFilter[index].filteredBiquadSample = 0;
        stage2SubStage1HaFilter[index].filteredBiquadSamplePointer = &stage2SubStage1HaFilter[index].filteredBiquadSample;
        stage2SubStage1HaFilter[index].inputDLPointerInitilizationValue = 0;
        stage2SubStage1HaFilter[index].inputDLPointer = &stage2SubStage1HaFilter[index].inputDLPointerInitilizationValue;
        stage2SubStage1HaFilter[index].outputDLPointerInitilizationValue = 0;
        stage2SubStage1HaFilter[index].outputDLPointer = &stage2SubStage1HaFilter[index].outputDLPointerInitilizationValue;
        memcpy(stage2SubStage1HaFilter[index].biquadBCoeff, b_stage1SubStage1Ha[index], sizeof(b_stage2SubStage1Ha[index]));
        memcpy(stage2SubStage1HaFilter[index].biquadACoeff, a_stage1SubStage1Ha[index], sizeof(a_stage2SubStage1Ha[index]));
    }
}

void initBiquadstage2SubStage1HbFilter
(
)
{
    for (int index = 0; index < NUM_BIQUAD_STAGES_STAGE1_SUBSTAGE1_HB_FILTER; index++)
    {
        stage2SubStage1HbFilter[index].currentBiquadSample = 0;
        stage2SubStage1HbFilter[index].currentBiquadSamplePointer = &stage2SubStage1HbFilter[index].currentBiquadSample;
        stage2SubStage1HbFilter[index].filteredBiquadSample = 0;
        stage2SubStage1HbFilter[index].filteredBiquadSamplePointer = &stage2SubStage1HbFilter[index].filteredBiquadSample;
        stage2SubStage1HbFilter[index].inputDLPointerInitilizationValue = 0;
        stage2SubStage1HbFilter[index].inputDLPointer = &stage2SubStage1HbFilter[index].inputDLPointerInitilizationValue;
        stage2SubStage1HbFilter[index].outputDLPointerInitilizationValue = 0;
        stage2SubStage1HbFilter[index].outputDLPointer = &stage2SubStage1HbFilter[index].outputDLPointerInitilizationValue;
        memcpy(stage2SubStage1HbFilter[index].biquadBCoeff, b_stage1SubStage1Hb[index], sizeof(b_stage2SubStage1Hb[index]));
        memcpy(stage2SubStage1HbFilter[index].biquadACoeff, a_stage1SubStage1Hb[index], sizeof(a_stage2SubStage1Hb[index]));
    }
}

void initBiquadstage3SubStage1HaFilter
(
)
{
    for (int index = 0; index < NUM_BIQUAD_STAGES_STAGE1_SUBSTAGE1_HA_FILTER; index++)
    {
        stage3SubStage1HaFilter[index].currentBiquadSample = 0;
        stage3SubStage1HaFilter[index].currentBiquadSamplePointer = &stage3SubStage1HaFilter[index].currentBiquadSample;
        stage3SubStage1HaFilter[index].filteredBiquadSample = 0;
        stage3SubStage1HaFilter[index].filteredBiquadSamplePointer = &stage3SubStage1HaFilter[index].filteredBiquadSample;
        stage3SubStage1HaFilter[index].inputDLPointerInitilizationValue = 0;
        stage3SubStage1HaFilter[index].inputDLPointer = &stage3SubStage1HaFilter[index].inputDLPointerInitilizationValue;
        stage3SubStage1HaFilter[index].outputDLPointerInitilizationValue = 0;
        stage3SubStage1HaFilter[index].outputDLPointer = &stage3SubStage1HaFilter[index].outputDLPointerInitilizationValue;
        memcpy(stage3SubStage1HaFilter[index].biquadBCoeff, b_stage1SubStage1Ha[index], sizeof(b_stage3SubStage1Ha[index]));
        memcpy(stage3SubStage1HaFilter[index].biquadACoeff, a_stage1SubStage1Ha[index], sizeof(a_stage3SubStage1Ha[index]));
    }
}

void initBiquadstage3SubStage1HbFilter
(
)
{
    for (int index = 0; index < NUM_BIQUAD_STAGES_STAGE1_SUBSTAGE1_HB_FILTER; index++)
    {
        stage3SubStage1HbFilter[index].currentBiquadSample = 0;
        stage3SubStage1HbFilter[index].currentBiquadSamplePointer = &stage3SubStage1HbFilter[index].currentBiquadSample;
        stage3SubStage1HbFilter[index].filteredBiquadSample = 0;
        stage3SubStage1HbFilter[index].filteredBiquadSamplePointer = &stage3SubStage1HbFilter[index].filteredBiquadSample;
        stage3SubStage1HbFilter[index].inputDLPointerInitilizationValue = 0;
        stage3SubStage1HbFilter[index].inputDLPointer = &stage3SubStage1HbFilter[index].inputDLPointerInitilizationValue;
        stage3SubStage1HbFilter[index].outputDLPointerInitilizationValue = 0;
        stage3SubStage1HbFilter[index].outputDLPointer = &stage3SubStage1HbFilter[index].outputDLPointerInitilizationValue;
        memcpy(stage3SubStage1HbFilter[index].biquadBCoeff, b_stage1SubStage1Hb[index], sizeof(b_stage3SubStage1Hb[index]));
        memcpy(stage3SubStage1HbFilter[index].biquadACoeff, a_stage1SubStage1Hb[index], sizeof(a_stage3SubStage1Hb[index]));
    }
}

void initBiquadstage4SubStage1HaFilter
(
)
{
    for (int index = 0; index < NUM_BIQUAD_STAGES_STAGE1_SUBSTAGE1_HA_FILTER; index++)
    {
        stage4SubStage1HaFilter[index].currentBiquadSample = 0;
        stage4SubStage1HaFilter[index].currentBiquadSamplePointer = &stage4SubStage1HaFilter[index].currentBiquadSample;
        stage4SubStage1HaFilter[index].filteredBiquadSample = 0;
        stage4SubStage1HaFilter[index].filteredBiquadSamplePointer = &stage4SubStage1HaFilter[index].filteredBiquadSample;
        stage4SubStage1HaFilter[index].inputDLPointerInitilizationValue = 0;
        stage4SubStage1HaFilter[index].inputDLPointer = &stage4SubStage1HaFilter[index].inputDLPointerInitilizationValue;
        stage4SubStage1HaFilter[index].outputDLPointerInitilizationValue = 0;
        stage4SubStage1HaFilter[index].outputDLPointer = &stage4SubStage1HaFilter[index].outputDLPointerInitilizationValue;
        memcpy(stage4SubStage1HaFilter[index].biquadBCoeff, b_stage1SubStage1Ha[index], sizeof(b_stage4SubStage1Ha[index]));
        memcpy(stage4SubStage1HaFilter[index].biquadACoeff, a_stage1SubStage1Ha[index], sizeof(a_stage4SubStage1Ha[index]));
    }
}

void initBiquadstage4SubStage1HbFilter
(
)
{
    for (int index = 0; index < NUM_BIQUAD_STAGES_STAGE1_SUBSTAGE1_HB_FILTER; index++)
    {
        stage4SubStage1HbFilter[index].currentBiquadSample = 0;
        stage4SubStage1HbFilter[index].currentBiquadSamplePointer = &stage4SubStage1HbFilter[index].currentBiquadSample;
        stage4SubStage1HbFilter[index].filteredBiquadSample = 0;
        stage4SubStage1HbFilter[index].filteredBiquadSamplePointer = &stage4SubStage1HbFilter[index].filteredBiquadSample;
        stage4SubStage1HbFilter[index].inputDLPointerInitilizationValue = 0;
        stage4SubStage1HbFilter[index].inputDLPointer = &stage4SubStage1HbFilter[index].inputDLPointerInitilizationValue;
        stage4SubStage1HbFilter[index].outputDLPointerInitilizationValue = 0;
        stage4SubStage1HbFilter[index].outputDLPointer = &stage4SubStage1HbFilter[index].outputDLPointerInitilizationValue;
        memcpy(stage4SubStage1HbFilter[index].biquadBCoeff, b_stage1SubStage1Hb[index], sizeof(b_stage4SubStage1Hb[index]));
        memcpy(stage4SubStage1HbFilter[index].biquadACoeff, a_stage1SubStage1Hb[index], sizeof(a_stage4SubStage1Hb[index]));
    }
}

void initBiquadstage5SubStage1HaFilter
(
)
{
    for (int index = 0; index < NUM_BIQUAD_STAGES_STAGE1_SUBSTAGE1_HA_FILTER; index++)
    {
        stage5SubStage1HaFilter[index].currentBiquadSample = 0;
        stage5SubStage1HaFilter[index].currentBiquadSamplePointer = &stage5SubStage1HaFilter[index].currentBiquadSample;
        stage5SubStage1HaFilter[index].filteredBiquadSample = 0;
        stage5SubStage1HaFilter[index].filteredBiquadSamplePointer = &stage5SubStage1HaFilter[index].filteredBiquadSample;
        stage5SubStage1HaFilter[index].inputDLPointerInitilizationValue = 0;
        stage5SubStage1HaFilter[index].inputDLPointer = &stage5SubStage1HaFilter[index].inputDLPointerInitilizationValue;
        stage5SubStage1HaFilter[index].outputDLPointerInitilizationValue = 0;
        stage5SubStage1HaFilter[index].outputDLPointer = &stage5SubStage1HaFilter[index].outputDLPointerInitilizationValue;
        memcpy(stage5SubStage1HaFilter[index].biquadBCoeff, b_stage1SubStage1Ha[index], sizeof(b_stage5SubStage1Ha[index]));
        memcpy(stage5SubStage1HaFilter[index].biquadACoeff, a_stage1SubStage1Ha[index], sizeof(a_stage5SubStage1Ha[index]));
    }
}

void initBiquadstage5SubStage1HbFilter
(
)
{
    for (int index = 0; index < NUM_BIQUAD_STAGES_STAGE1_SUBSTAGE1_HB_FILTER; index++)
    {
        stage5SubStage1HbFilter[index].currentBiquadSample = 0;
        stage5SubStage1HbFilter[index].currentBiquadSamplePointer = &stage5SubStage1HbFilter[index].currentBiquadSample;
        stage5SubStage1HbFilter[index].filteredBiquadSample = 0;
        stage5SubStage1HbFilter[index].filteredBiquadSamplePointer = &stage5SubStage1HbFilter[index].filteredBiquadSample;
        stage5SubStage1HbFilter[index].inputDLPointerInitilizationValue = 0;
        stage5SubStage1HbFilter[index].inputDLPointer = &stage5SubStage1HbFilter[index].inputDLPointerInitilizationValue;
        stage5SubStage1HbFilter[index].outputDLPointerInitilizationValue = 0;
        stage5SubStage1HbFilter[index].outputDLPointer = &stage5SubStage1HbFilter[index].outputDLPointerInitilizationValue;
        memcpy(stage5SubStage1HbFilter[index].biquadBCoeff, b_stage1SubStage1Hb[index], sizeof(b_stage5SubStage1Hb[index]));
        memcpy(stage5SubStage1HbFilter[index].biquadACoeff, a_stage1SubStage1Hb[index], sizeof(a_stage5SubStage1Hb[index]));
    }
}

void initBiquadstage6SubStage1HaFilter
(
)
{
    for (int index = 0; index < NUM_BIQUAD_STAGES_STAGE1_SUBSTAGE1_HA_FILTER; index++)
    {
        stage6SubStage1HaFilter[index].currentBiquadSample = 0;
        stage6SubStage1HaFilter[index].currentBiquadSamplePointer = &stage6SubStage1HaFilter[index].currentBiquadSample;
        stage6SubStage1HaFilter[index].filteredBiquadSample = 0;
        stage6SubStage1HaFilter[index].filteredBiquadSamplePointer = &stage6SubStage1HaFilter[index].filteredBiquadSample;
        stage6SubStage1HaFilter[index].inputDLPointerInitilizationValue = 0;
        stage6SubStage1HaFilter[index].inputDLPointer = &stage6SubStage1HaFilter[index].inputDLPointerInitilizationValue;
        stage6SubStage1HaFilter[index].outputDLPointerInitilizationValue = 0;
        stage6SubStage1HaFilter[index].outputDLPointer = &stage6SubStage1HaFilter[index].outputDLPointerInitilizationValue;
        memcpy(stage6SubStage1HaFilter[index].biquadBCoeff, b_stage1SubStage1Ha[index], sizeof(b_stage6SubStage1Ha[index]));
        memcpy(stage6SubStage1HaFilter[index].biquadACoeff, a_stage1SubStage1Ha[index], sizeof(a_stage6SubStage1Ha[index]));
    }
}

void initBiquadstage6SubStage1HbFilter
(
)
{
    for (int index = 0; index < NUM_BIQUAD_STAGES_STAGE1_SUBSTAGE1_HB_FILTER; index++)
    {
        stage6SubStage1HbFilter[index].currentBiquadSample = 0;
        stage6SubStage1HbFilter[index].currentBiquadSamplePointer = &stage6SubStage1HbFilter[index].currentBiquadSample;
        stage6SubStage1HbFilter[index].filteredBiquadSample = 0;
        stage6SubStage1HbFilter[index].filteredBiquadSamplePointer = &stage6SubStage1HbFilter[index].filteredBiquadSample;
        stage6SubStage1HbFilter[index].inputDLPointerInitilizationValue = 0;
        stage6SubStage1HbFilter[index].inputDLPointer = &stage6SubStage1HbFilter[index].inputDLPointerInitilizationValue;
        stage6SubStage1HbFilter[index].outputDLPointerInitilizationValue = 0;
        stage6SubStage1HbFilter[index].outputDLPointer = &stage6SubStage1HbFilter[index].outputDLPointerInitilizationValue;
        memcpy(stage6SubStage1HbFilter[index].biquadBCoeff, b_stage1SubStage1Hb[index], sizeof(b_stage6SubStage1Hb[index]));
        memcpy(stage6SubStage1HbFilter[index].biquadACoeff, a_stage1SubStage1Hb[index], sizeof(a_stage6SubStage1Hb[index]));
    }
}

void initBiquadstage7SubStage1HaFilter
(
)
{
    for (int index = 0; index < NUM_BIQUAD_STAGES_STAGE1_SUBSTAGE1_HA_FILTER; index++)
    {
        stage7SubStage1HaFilter[index].currentBiquadSample = 0;
        stage7SubStage1HaFilter[index].currentBiquadSamplePointer = &stage7SubStage1HaFilter[index].currentBiquadSample;
        stage7SubStage1HaFilter[index].filteredBiquadSample = 0;
        stage7SubStage1HaFilter[index].filteredBiquadSamplePointer = &stage7SubStage1HaFilter[index].filteredBiquadSample;
        stage7SubStage1HaFilter[index].inputDLPointerInitilizationValue = 0;
        stage7SubStage1HaFilter[index].inputDLPointer = &stage7SubStage1HaFilter[index].inputDLPointerInitilizationValue;
        stage7SubStage1HaFilter[index].outputDLPointerInitilizationValue = 0;
        stage7SubStage1HaFilter[index].outputDLPointer = &stage7SubStage1HaFilter[index].outputDLPointerInitilizationValue;
        memcpy(stage7SubStage1HaFilter[index].biquadBCoeff, b_stage1SubStage1Ha[index], sizeof(b_stage7SubStage1Ha[index]));
        memcpy(stage7SubStage1HaFilter[index].biquadACoeff, a_stage1SubStage1Ha[index], sizeof(a_stage7SubStage1Ha[index]));
    }
}

void initBiquadstage7SubStage1HbFilter
(
)
{
    for (int index = 0; index < NUM_BIQUAD_STAGES_STAGE1_SUBSTAGE1_HB_FILTER; index++)
    {
        stage7SubStage1HbFilter[index].currentBiquadSample = 0;
        stage7SubStage1HbFilter[index].currentBiquadSamplePointer = &stage7SubStage1HbFilter[index].currentBiquadSample;
        stage7SubStage1HbFilter[index].filteredBiquadSample = 0;
        stage7SubStage1HbFilter[index].filteredBiquadSamplePointer = &stage7SubStage1HbFilter[index].filteredBiquadSample;
        stage7SubStage1HbFilter[index].inputDLPointerInitilizationValue = 0;
        stage7SubStage1HbFilter[index].inputDLPointer = &stage7SubStage1HbFilter[index].inputDLPointerInitilizationValue;
        stage7SubStage1HbFilter[index].outputDLPointerInitilizationValue = 0;
        stage7SubStage1HbFilter[index].outputDLPointer = &stage7SubStage1HbFilter[index].outputDLPointerInitilizationValue;
        memcpy(stage7SubStage1HbFilter[index].biquadBCoeff, b_stage1SubStage1Hb[index], sizeof(b_stage7SubStage1Hb[index]));
        memcpy(stage7SubStage1HbFilter[index].biquadACoeff, a_stage1SubStage1Hb[index], sizeof(a_stage7SubStage1Hb[index]));
    }
}

void initBiquadstage8SubStage1HaFilter
(
)
{
    for (int index = 0; index < NUM_BIQUAD_STAGES_STAGE1_SUBSTAGE1_HA_FILTER; index++)
    {
        stage8SubStage1HaFilter[index].currentBiquadSample = 0;
        stage8SubStage1HaFilter[index].currentBiquadSamplePointer = &stage8SubStage1HaFilter[index].currentBiquadSample;
        stage8SubStage1HaFilter[index].filteredBiquadSample = 0;
        stage8SubStage1HaFilter[index].filteredBiquadSamplePointer = &stage8SubStage1HaFilter[index].filteredBiquadSample;
        stage8SubStage1HaFilter[index].inputDLPointerInitilizationValue = 0;
        stage8SubStage1HaFilter[index].inputDLPointer = &stage8SubStage1HaFilter[index].inputDLPointerInitilizationValue;
        stage8SubStage1HaFilter[index].outputDLPointerInitilizationValue = 0;
        stage8SubStage1HaFilter[index].outputDLPointer = &stage8SubStage1HaFilter[index].outputDLPointerInitilizationValue;
        memcpy(stage8SubStage1HaFilter[index].biquadBCoeff, b_stage1SubStage1Ha[index], sizeof(b_stage8SubStage1Ha[index]));
        memcpy(stage8SubStage1HaFilter[index].biquadACoeff, a_stage1SubStage1Ha[index], sizeof(a_stage8SubStage1Ha[index]));
    }
}

void initBiquadstage8SubStage1HbFilter
(
)
{
    for (int index = 0; index < NUM_BIQUAD_STAGES_STAGE1_SUBSTAGE1_HB_FILTER; index++)
    {
        stage8SubStage1HbFilter[index].currentBiquadSample = 0;
        stage8SubStage1HbFilter[index].currentBiquadSamplePointer = &stage8SubStage1HbFilter[index].currentBiquadSample;
        stage8SubStage1HbFilter[index].filteredBiquadSample = 0;
        stage8SubStage1HbFilter[index].filteredBiquadSamplePointer = &stage8SubStage1HbFilter[index].filteredBiquadSample;
        stage8SubStage1HbFilter[index].inputDLPointerInitilizationValue = 0;
        stage8SubStage1HbFilter[index].inputDLPointer = &stage8SubStage1HbFilter[index].inputDLPointerInitilizationValue;
        stage8SubStage1HbFilter[index].outputDLPointerInitilizationValue = 0;
        stage8SubStage1HbFilter[index].outputDLPointer = &stage8SubStage1HbFilter[index].outputDLPointerInitilizationValue;
        memcpy(stage8SubStage1HbFilter[index].biquadBCoeff, b_stage1SubStage1Hb[index], sizeof(b_stage8SubStage1Hb[index]));
        memcpy(stage8SubStage1HbFilter[index].biquadACoeff, a_stage1SubStage1Hb[index], sizeof(a_stage8SubStage1Hb[index]));
    }
}

void biquad_filt_circ_buff_typed(const short b[3], const short a[2],
                                 short inputSample, short inputDL[3],
                                 short outputDL[2], short *inputDLPointer,
                                 short *outputDLPointer)
{
  int i;
  int q0;
  int q1;
  short localInputDLPointer;
  (*inputDLPointer)++;
  if (*inputDLPointer > 3) {
    *inputDLPointer = 1;
  }
  (*outputDLPointer)++;
  if (*outputDLPointer > 2) {
    *outputDLPointer = 1;
  }
  q1 = *inputDLPointer - 1;
  inputDL[q1] = inputSample;
  q1 = b[0] * inputDL[q1];
  q1 = (q1 >> 1) +
       ((((unsigned int)q1 & 1U) == 1U) && (((unsigned int)q1 & 2U) != 0U));
  if (q1 > 536870911) {
    q1 = MAX_int32_T;
  } else {
    q1 <<= 2;
  }
  localInputDLPointer = (short)(*inputDLPointer - 1);
  if (localInputDLPointer < 1) {
    localInputDLPointer = 3;
  }
  i = b[1] * inputDL[localInputDLPointer - 1];
  q1 = ((((q1 >> 2) + ((((unsigned int)q1 & 2U) != 0U) &&
                       (((unsigned int)q1 & 1U) != 0U))) +
         ((((unsigned int)q1 & 3U) == 2U) && (((unsigned int)q1 & 4U) != 0U))) +
        (i >> 1)) +
       ((((unsigned int)i & 1U) == 1U) && (((unsigned int)i & 2U) != 0U));
  if (q1 > 536870911) {
    q1 = MAX_int32_T;
  } else if (q1 <= -536870912) {
    q1 = MIN_int32_T;
  } else {
    q1 <<= 2;
  }
  localInputDLPointer--;
  if (localInputDLPointer < 1) {
    localInputDLPointer = 3;
  }
  i = b[2] * inputDL[localInputDLPointer - 1];
  q1 = ((((q1 >> 2) + ((((unsigned int)q1 & 2U) != 0U) &&
                       (((unsigned int)q1 & 1U) != 0U))) +
         ((((unsigned int)q1 & 3U) == 2U) && (((unsigned int)q1 & 4U) != 0U))) +
        (i >> 1)) +
       ((((unsigned int)i & 1U) == 1U) && (((unsigned int)i & 2U) != 0U));
  if (q1 > 536870911) {
    q0 = MAX_int32_T;
  } else if (q1 <= -536870912) {
    q0 = MIN_int32_T;
  } else {
    q0 = q1 << 2;
  }
  localInputDLPointer = (short)(*outputDLPointer - 1);
  if (localInputDLPointer < 1) {
    localInputDLPointer = 2;
  }
  q1 = -a[0];
  if (-a[0] > 32767) {
    q1 = 32767;
  }
  q1 *= outputDL[localInputDLPointer - 1];
  q1 = ((q1 >> 1) +
        ((((unsigned int)q1 & 1U) == 1U) && (((unsigned int)q1 & 2U) != 0U)))
       << 2;
  localInputDLPointer--;
  if (localInputDLPointer < 1) {
    localInputDLPointer = 2;
  }
  i = -a[1];
  if (-a[1] > 32767) {
    i = 32767;
  }
  i *= outputDL[localInputDLPointer - 1];
  q1 = ((((q1 >> 2) + ((((unsigned int)q1 & 2U) != 0U) &&
                       (((unsigned int)q1 & 1U) != 0U))) +
         ((((unsigned int)q1 & 3U) == 2U) && (((unsigned int)q1 & 4U) != 0U))) +
        (i >> 1)) +
       ((((unsigned int)i & 1U) == 1U) && (((unsigned int)i & 2U) != 0U));
  if (q1 > 536870911) {
    i = MAX_int32_T;
  } else if (q1 <= -536870912) {
    i = MIN_int32_T;
  } else {
    i = q1 << 2;
  }
  q0 = (q0 >> 1) +
       ((((unsigned int)q0 & 1U) == 1U) && (((unsigned int)q0 & 2U) != 0U));
  q1 = (i >> 1) +
       ((((unsigned int)i & 1U) == 1U) && (((unsigned int)i & 2U) != 0U));
  if ((q0 < 0) && (q1 < MIN_int32_T - q0)) {
    q1 = MIN_int32_T;
  } else if ((q0 > 0) && (q1 > MAX_int32_T - q0)) {
    q1 = MAX_int32_T;
  } else {
    q1 += q0;
  }
  q1 = ((q1 >> 14) + ((((unsigned int)q1 & 8192U) != 0U) &&
                      (((unsigned int)q1 & 8191U) != 0U))) +
       ((((unsigned int)q1 & 16383U) == 8192U) &&
        (((unsigned int)q1 & 16384U) != 0U));
  if (q1 > 32767) {
    q1 = 32767;
  } else if (q1 < -32768) {
    q1 = -32768;
  }
  outputDL[*outputDLPointer - 1] = (short)q1;
}

void setupLimiterBuffers
(
)
{
    for (int index2 = 0; index2 < 1; index2++)
    {
        init_limiter_buffers(limiterMemOutSfuFcBuffers[index2], limiterMemInFcSfuBuffers[index2], limiterMemOutSfuFcTask[index2], limiterMemInSfuFcTask[index2], limiterArgPointer[index2]);
        bind_limiter_ports(limiterMemOutPort[index2], limiterMemInPort[index2], getGraphCtx(1), index2);
        //! ideally this is moved... maybe into bind_limter_ports? Maybe not?
        for (int index = 0; index < LIMITER_NUM_MEMOUT_BUFFERS; index++)
        {
            limiterArgPointer[index2][index]->limiterMemOutPortLocal = limiterMemOutPort[index2][index];
            limiterArgPointer[index2][index]->limiterMemInPortLocal = limiterMemInPort[index2][index];
        }
    }
}
