#include "fal_audio_architecture.h"
#include "fal_limiter.h"
#include <stdlib.h>

void fal_Circular_Buffer_Construct
( 
    FAL_Circular_Buffer *circularBuffer,
    size_t cBufferLength
)
{
    circularBuffer->cBufferLength = cBufferLength;
    circularBuffer->cBuffer = malloc(sizeof(float) * cBufferLength);
    circularBuffer->writePointer = circularBuffer->cBuffer;
    circularBuffer->readPointer = circularBuffer->cBuffer + 1;
}

void fal_Audio_Arch_Construct
( 
    FAL_Audio_Arch *audioArchitecturePointer,
    FAL_Circular_Buffer *circularBuffer,
    FAL_Audio_Limiter *audioLimiter,
    int bandID
)
{
    audioArchitecturePointer->circularBuffer = circularBuffer;
    audioArchitecturePointer->audioLimiter = audioLimiter;
    audioArchitecturePointer->bandID = bandID;
}

void find_Circular_Buffer_Pointers
(
    FAL_Circular_Buffer *circularBuffer
)
{
    if (circularBuffer->writePointer == circularBuffer->cBuffer + circularBuffer->cBufferLength - 1)
    {
        circularBuffer->writePointer = circularBuffer->cBuffer;
    } else
    {
        circularBuffer->writePointer += 1;
    }
    if (circularBuffer->readPointer == circularBuffer->cBuffer + circularBuffer->cBufferLength - 1)
    {
        circularBuffer->readPointer = circularBuffer->cBuffer;
    } else
    {
        circularBuffer->readPointer += 1;
    }
}

void initMultiRateMultiBandLimiter(void)
{
    setupLimiterBuffers();
    initMultiRateMixers();
    initBiquadstage2SubStage1UpHaFilter();
    initBiquadstage2SubStage1UpHbFilter();
    initBiquadstage3SubStage1UpHaFilter();
    initBiquadstage3SubStage1UpHbFilter();
    initBiquadstage4SubStage1UpHaFilter();
    initBiquadstage4SubStage1UpHbFilter();
    initBiquadstage5SubStage1UpHaFilter();
    initBiquadstage5SubStage1UpHbFilter();
    initBiquadstage6SubStage1UpHaFilter();
    initBiquadstage6SubStage1UpHbFilter();
    initBiquadstage7SubStage1UpHaFilter();
    initBiquadstage7SubStage1UpHbFilter();
    initBiquadstage8SubStage1UpHaFilter();
    initBiquadstage8SubStage1UpHbFilter();
    initBiquadstage1SubStage1HaFilter();
    initBiquadstage1SubStage1HbFilter();
    initBiquadstage2SubStage1HaFilter();
    initBiquadstage2SubStage1HbFilter();
    initBiquadstage3SubStage1HaFilter();
    initBiquadstage3SubStage1HbFilter();
    initBiquadstage4SubStage1HaFilter();
    initBiquadstage4SubStage1HbFilter();
    initBiquadstage5SubStage1HaFilter();
    initBiquadstage5SubStage1HbFilter();
    initBiquadstage6SubStage1HaFilter();
    initBiquadstage6SubStage1HbFilter();
    initBiquadstage7SubStage1HaFilter();
    initBiquadstage7SubStage1HbFilter();
    initBiquadstage8SubStage1HaFilter();
    initBiquadstage8SubStage1HbFilter();
}
