#ifndef __AUDIO_PERIPHERIELS_H__
#define __AUDIO_PERIPHERIELS_H__

#include "pmsis.h"

pi_err_t setup_PDM_stream(int sai_channel);
pi_err_t closeSAIPorts(void);
pi_err_t I2STransmissionHandler(uint32_t startStopCmd);
pi_device_t* getI2sDevice(int sai_channel);

#ifdef IS_3_7_BOARD
pi_err_t open_dac(void);
#endif

#endif // __AUDIO_PERIPHERIELS_H__
