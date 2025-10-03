#include <stdint.h>

#define NUM_EARS 1


/**
 * @brief  Initialize the ANC FC processing component. Call once before calling other library functions.
 *
 * @param  sfu_volume_indices  SFU volume IDs of the feedbackFilterGain nodes.
 */
void anc_fc_init(uint32_t sfu_volume_indices[NUM_EARS]);


/**
 * @brief  Process a frame of audio data coming from the SFU and set new feedback filter gains.
 *
 * @param  feedback_data  Audio samples received from the feedbackMemOut SFU nodes. One sample per node, Q0.31.
 */
void anc_fc_process_sample(int32_t feedback_data[NUM_EARS]);
