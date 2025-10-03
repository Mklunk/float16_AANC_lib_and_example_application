#ifndef __ADC_H__
#define __ADC_H__

#include "pmsis.h"

#define ADC_ENABLE_SWITCH   (PI_PAD_039)   
// #define ADC_ENABLE_SWITCH   (PI_PAD_067) //<- if using 3.7
// #define ANALOG_BOOM_SWITCH  (PI_PAD_044)

// ADC CONFIGS
#define ADC_WS_DELAY        (1)
#define ADC_WS_TYPE         (1)
#define ADC_CHANNEL_NUMBER  (1)

// ADC Channel Assignments
#define BOOM_MIC_ADC_CHANNEL        TLV320_INPUT_CH4
#define BLUETOOTH_ADC_CHANNEL       TLV320_INPUT_CH3
#define RADIO_ADC_CHANNEL           TLV320_INPUT_CH3
#define EXT_RADIO_ADC_CHANNEL       TLV320_INPUT_CH2

// TDM Slot Assignments
#define BOOM_MIC_TDM_SLOT           2
#define BLUETOOTH_TDM_SLOT          3
#define RADIO_TDM_SLOT              1
#define EXT_RADIO_TDM_SLOT          0

// Channel Gain Settings
#define BOOM_MIC_GAIN               7
#define BLUETOOTH_GAIN              0
#define RADIO_GAIN                  0
#define EXT_RADIO_GAIN              0

// Digital Volume Settings
#define BOOM_MIC_VOLUME             0
#define BLUETOOTH_VOLUME            -10
#define RADIO_VOLUME                0
#define EXT_RADIO_VOLUME            -2

// Channel Indices for Power Management
#define UNUSED_CHANNEL_0            0
#ifdef IS_LEFT_CUP
    #define UNUSED_CHANNEL_1        1
    #define BOOM_MIC_CH2            2
    #define BLUETOOTH_CH3           3
#else
    #define INT_RADIO_CH1           1
    #define EXT_RADIO_CH2           2
    #define UNUSED_CHANNEL_3        3
#endif
#define UNUSED_CHANNEL_4            4
#define UNUSED_CHANNEL_5            5
#define UNUSED_CHANNEL_6            6
#define UNUSED_CHANNEL_7            7

// ADC State(s)
typedef enum
{
    ADC_SLEEP_TRANSITION,
    ADC_SLEEP,
    ADC_WAKE_TRANSITION,
    ADC_WAKE,
    ADC_NONE
} adcState;

int setupADC(pi_device_t *i2sDevice2);
int wakeADC();
int sleepADC();
adcState getRightAdcState();
adcState getLeftAdcState();
void setRightAdcState(adcState rightAdcState);
void setLeftAdcState(adcState leftAdcState);

#endif // __ADC_H__