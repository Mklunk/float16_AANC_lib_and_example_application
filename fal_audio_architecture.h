#ifndef __FAL_AUDIO_ARCHITECTURE_H__
#define __FAL_AUDIO_ARCHITECTURE_H__

#include "sfu_pmsis_runtime.h"
// TODO: Re-enable this once the protectedTransparencyG graph is generated
// #include "protectedTransparencyG_L2_Descr.h"
#include <stddef.h>

// Forward Declarations
//! TO DO: I need to fix this so one has _s and the other _t... to distinguish between the struct name and the aliased typedef...
typedef struct FAL_Audio_Limiter FAL_Audio_Limiter;

// Structures
//! TO DO ... make sure this is added in development... Allie had it as a annoyomous struct (which is fine until we need forward declaration!)
typedef struct graph_ctx {
    int graphNum;
    pi_sfu_graph_t* graph;
} graph_ctx;

typedef struct FAL_Circular_Buffer 
{
    int16_t  *cBuffer;
    size_t  cBufferLength;
    int16_t  *readPointer;
    int16_t  *writePointer;
} FAL_Circular_Buffer;

typedef struct FAL_Audio_Arch 
{
    FAL_Circular_Buffer *circularBuffer;
    FAL_Audio_Limiter   *audioLimiter;
    int8_t bandID;
} FAL_Audio_Arch;

// Functions Prototypes
void fal_Circular_Buffer_Construct
(
    FAL_Circular_Buffer *circularBuffer,
    size_t               cBufferLength
);

void fal_Audio_Arch_Construct
( 
    FAL_Audio_Arch *audioArchitecturePointer,
    FAL_Circular_Buffer *circularBuffer,
    FAL_Audio_Limiter *audioLimiter,
    int bandID
);

void find_Circular_Buffer_Pointers
(
    FAL_Circular_Buffer *circularBuffer
);

void initMultiRateMultiBandLimiter(void);

#endif // __FAL_AUDIO_ARCHITECTURE_H__
