#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#include "sfu_pmsis_runtime.h"

#define AANC_FRAME_ADVANCE 1024


void elevearAancInit(pi_sfu_graph_t *sfuGraph, int32_t ffFilterNodeId);

void elevearAancPrepareClusterTask(float *outerMicBuffer, float *innerMicBuffer,
                                   bool enableAdaptation);
void elevearAancProcessClusterTask();
void elevearAancClusterTaskCleanup();

#ifdef __cplusplus
}
#endif
